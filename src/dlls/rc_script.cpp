// ReCoF campaign scripts (B593, docs/scripting.md). A custom campaign in cryoffear/custom/<folder>/ can have scripts in
// AngelScript: scripts/main.as for every map of it and scripts/maps/<map>.as for one map. They run here, in the server,
// so single player, co-op and a dedicated server behave the same.
//
// What keeps the player safe:
// - a script has only what rc_script_api.cpp and rc_script_string.cpp register: no files, network, console or native
//   code; AngelScript's saved bytecode is never loaded, only source text
// - entities are handles that check themselves (RcEnt), never the game's pointers
// - a call that takes longer than RC_CALL_MS is stopped and its script switched off; memory is counted; strings,
//   timers, created entities, network messages and the map's string memory have limits
// - scripts are read from the running campaign's own folder, and only for maps that are in that folder too
//
// Both scripts start again on every map, after a load too, so a script's variables never depend on how the player got
// there; what has to last is kept in the Store, which goes into the saves.
#include <string>
#include <map>
#include <set>
#include <vector>
#include <new>
#include <chrono>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "saverestore.h"
#include "player.h"
#define RC_SCRIPT_INTERNAL
#include "rc_script.h"
#include "../external/angelscript/add_on/scriptarray/scriptarray.h"
#include "../external/angelscript/add_on/scriptmath/scriptmath.h"
#ifndef _WIN32
#include <dirent.h>
#endif

#define RC_CALL_MS			500		// the longest an event, a timer or a trigger_script may take
#define RC_START_MS			3000	// the same for OnPrecache, the globals and the map's start
#define RC_MEMORY_SOFT		( 32 * 1024 * 1024 )
#define RC_MEMORY_HARD		( 96 * 1024 * 1024 )
#define RC_OBJECTS_MAX		10000	// script objects and arrays alive: the collector's work grows with their square
#define RC_FILE_MAX			( 512 * 1024 )
#define RC_FILES_MAX		64
#define RC_NEST_MAX			200		// brackets inside brackets in the source
#define RC_DEPTH_MAX		8		// a script that fires a trigger_script that fires...
#define RC_ERRORS_MAX		25		// on one map, then the script is switched off
#define RC_TIMERS_MAX		256
#define RC_EVENTS_MAX		256		// waiting for the next frame
#define RC_KEEP_MAX			( 1024 * 1024 )
#define RC_STORE_MAX		128

enum { EV_PRECACHE, EV_START, EV_RESTORE, EV_SPAWN, EV_DEATH, EV_KILLED, EV_USE, EV_LEVEL, EV_PAGE, EV_COUNT };
static const char *s_pszEvents[EV_COUNT][2] =
{
	{ "OnPrecache", "void OnPrecache()" },
	{ "OnMapStart", "void OnMapStart()" },
	{ "OnMapRestore", "void OnMapRestore()" },
	{ "OnPlayerSpawn", "void OnPlayerSpawn(Player@ player)" },
	{ "OnPlayerDeath", "void OnPlayerDeath(Player@ player)" },
	{ "OnMonsterKilled", "void OnMonsterKilled(Entity@ monster, Entity@ killer)" },
	{ "OnUse", "void OnUse(Player@ player, Entity@ used)" },
	{ "OnLevelChange", "void OnLevelChange(const string &in map)" },
	{ "OnPage", "void OnPage(Player@ player, const string &in name, const string &in value)" },	// B606
};

struct RcScript
{
	const char			*pszName;	// "map", "main"
	asIScriptModule		*pModule;
	bool				bOn;
	int					nErrors;
	asIScriptFunction	*pEvent[EV_COUNT];
};
static RcScript s_Script[2] = { { "map" }, { "main" } };	// the map's own first, so its functions win for trigger_script

struct RcTimer
{
	int					id;
	asIScriptFunction	*pFunc;
	float				flNext, flEvery;	// flEvery 0: once
	RcScript			*pScript;
};
struct RcEvent
{
	int			iEvent;
	RcEnt		*a, *b;
	std::string	name, value;	// EV_PAGE
};

static asIScriptEngine *s_pEngine;
static std::vector<asIScriptContext *> s_Contexts;
static std::vector<RcTimer> s_Timers;
static std::vector<RcEvent> s_Events;
static std::map<int, RcEnt *> s_Ents;
static std::set<std::string> s_Models, s_Sounds, s_Classes;	// what this map precached
static std::map<std::string, string_t> s_Kept;
static size_t s_nMemory, s_nKept;
static int s_nDepth, s_nTimerId, s_nMessages, s_nCheckErrors;
static bool s_bRunning, s_bLoading, s_bRestored, s_bActive, s_bLateSaid, s_bNoMemory;
static const char *s_pszStopped;	// why the running call was stopped, NULL when it was not
static std::chrono::steady_clock::time_point s_Deadline;
static bool s_bWasAlive[33];
std::map<std::string, std::string> g_RcStore;
std::vector<RcDoc> g_RcDocs;

//-----------------------------------------------------------------------------
// memory, messages
//-----------------------------------------------------------------------------
void *RcScriptAlloc( size_t n )
{
	if ( n > RC_MEMORY_HARD || s_nMemory + n > RC_MEMORY_HARD )
		return NULL;
	size_t *p = (size_t *)malloc( n + 16 );
	if ( !p )
		return NULL;
	*p = n;
	s_nMemory += n;
	return (char *)p + 16;
}

void RcScriptFree( void *p )
{
	if ( !p )
		return;
	size_t *q = (size_t *)( (char *)p - 16 );
	s_nMemory -= *q;
	free( q );
}

// an array asks here: refused at the soft limit, which the add-on turns into an "Out of memory" error in the script
static void *RcArrayAlloc( size_t n )
{
	if ( s_nMemory + n > RC_MEMORY_SOFT )
	{
		s_bNoMemory = true;	// the script gets an error of its own making from the array: say the real one
		return NULL;
	}
	return RcScriptAlloc( n );
}

void RcSay( const char *fmt, ... )
{
	char sz[900];
	va_list ap;
	va_start( ap, fmt );
	_vsnprintf( sz, sizeof( sz ) - 2, fmt, ap );
	va_end( ap );
	sz[sizeof( sz ) - 2] = 0;
	strcat( sz, "\n" );
	g_engfuncs.pfnServerPrint( sz );
}

void RcThrow( const char *fmt, ... )
{
	char sz[400];
	va_list ap;
	va_start( ap, fmt );
	_vsnprintf( sz, sizeof( sz ) - 1, fmt, ap );
	va_end( ap );
	sz[sizeof( sz ) - 1] = 0;
	asIScriptContext *ctx = asGetActiveContext();
	if ( ctx )
		ctx->SetException( sz );
}

void RcCheck( int r, const char *pszWhat )
{
	if ( r < 0 )
		RcSay( "ReCoF scripts: internal error %d registering %s", r, pszWhat );
}

void RcDocAdd( const char *group, const char *type, const char *ns, const char *decl, const char *doc )
{
	RcDoc d;
	d.group = group;
	d.type = type;
	d.ns = ns;
	d.decl = decl;
	d.doc = doc;
	g_RcDocs.push_back( d );
}

static std::string RcLow( const char *psz )
{
	std::string s( psz ? psz : "" );
	for ( size_t i = 0; i < s.length(); i++ )
		s[i] = s[i] == '\\' ? '/' : (char)tolower( (unsigned char)s[i] );
	return s;
}

//-----------------------------------------------------------------------------
// what this map precached
//-----------------------------------------------------------------------------
void RcScript_NoteAsset( const char *pszName, bool bSound )
{
	if ( pszName && pszName[0] == '!' )
		pszName++;
	( bSound ? s_Sounds : s_Models ).insert( RcLow( pszName ) );
}

void RcScript_NoteClass( const char *pszClass )
{
	s_Classes.insert( RcLow( pszClass ) );
}

bool RcAssetKnown( const char *pszName, bool bSound )
{
	const std::set<std::string> &s = bSound ? s_Sounds : s_Models;
	return s.find( RcLow( pszName ) ) != s.end();
}

bool RcClassKnown( const char *pszClass )
{
	return s_Classes.find( RcLow( pszClass ) ) != s_Classes.end();
}

// true for an asset asked for after the map started that it did not precache, while scripts run: an entity a script
// made or changed needs it, and the engine would end the game
bool RcScript_LateAsset( const char *pszName, bool bSound )
{
	if ( !s_bRunning || !s_bActive || !pszName || !pszName[0] || pszName[0] == '*' )
		return false;
	if ( pszName[0] == '!' )
		pszName++;
	if ( RcAssetKnown( pszName, bSound ) )
		return false;
	if ( !s_bLateSaid )
	{
		s_bLateSaid = true;
		RcSay( "ReCoF scripts: %s is needed but was not loaded with the map: ask for it in OnPrecache", pszName );
	}
	return true;
}

bool RcLoading( void )
{
	return s_bLoading;
}

bool RcSpend( size_t n )
{
	if ( s_nKept + n > RC_KEEP_MAX )
	{
		RcThrow( "too much text given to entities and players on this map" );
		return false;
	}
	s_nKept += n;
	return true;
}

string_t RcKeep( const char *psz )
{
	std::map<std::string, string_t>::iterator it = s_Kept.find( psz );
	if ( it != s_Kept.end() )
		return it->second;
	if ( !RcSpend( strlen( psz ) + 1 ) )
		return 0;
	string_t i = ALLOC_STRING( psz );
	s_Kept[psz] = i;
	return i;
}

bool RcMessageAllowed( void )
{
	return ++s_nMessages <= 64;
}

//-----------------------------------------------------------------------------
// entities
//-----------------------------------------------------------------------------
CBaseEntity *RcEnt::Get( void ) const
{
	if ( index < 0 )
		return NULL;
	edict_t *p = INDEXENT( index );
	if ( !p || p->free || p->serialnumber != serial || ( p->v.flags & FL_KILLME ) || !p->pvPrivateData )
		return NULL;
	return CBaseEntity::Instance( p );
}

CBasePlayer *RcEnt::Player( void ) const
{
	CBaseEntity *p = Get();
	return p && p->IsPlayer() ? (CBasePlayer *)p : NULL;
}

static void RcCopy( char *pszOut, const char *psz, int n )
{
	strncpy( pszOut, psz ? psz : "", n - 1 );
	pszOut[n - 1] = 0;
}

RcEnt *RcScriptWrap( CBaseEntity *pEntity )
{
	if ( !pEntity || !pEntity->pev )
		return NULL;
	edict_t *p = pEntity->edict();
	int i = ENTINDEX( p );
	std::map<int, RcEnt *>::iterator it = s_Ents.find( i );
	RcEnt *e = it != s_Ents.end() ? it->second : NULL;
	if ( e && e->serial != p->serialnumber )
	{
		e->index = -1;
		e->Release();
		e = NULL;
	}
	if ( !e )
	{
		e = new RcEnt();
		e->refs = 1;	// this table's
		e->index = i;
		e->serial = p->serialnumber;
		s_Ents[i] = e;
	}
	RcCopy( e->szClass, STRING( p->v.classname ), sizeof( e->szClass ) );
	RcCopy( e->szName, STRING( p->v.targetname ), sizeof( e->szName ) );
	e->vecLast = p->v.origin;
	return e;
}

static void RcForgetEntities( void )
{
	for ( std::map<int, RcEnt *>::iterator it = s_Ents.begin(); it != s_Ents.end(); ++it )
	{
		it->second->index = -1;
		it->second->Release();
	}
	s_Ents.clear();
}

//-----------------------------------------------------------------------------
// running a function
//-----------------------------------------------------------------------------
static void RcLimit( int ms )
{
	s_Deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds( ms );
	s_pszStopped = NULL;
	s_bNoMemory = false;
}

// before every statement of a script
static void RcLine( asIScriptContext *ctx, void * )
{
	static unsigned int s_n;
	if ( s_nMemory > RC_MEMORY_SOFT )
		s_pszStopped = "it uses too much memory";
	else if ( !( ++s_n & 31 ) )
	{
		asUINT nObjects = 0;
		s_pEngine->GetGCStatistics( &nObjects );
		if ( nObjects > RC_OBJECTS_MAX )
			s_pszStopped = "it has too many objects";
		else if ( std::chrono::steady_clock::now() > s_Deadline )
			s_pszStopped = "it took too long";
	}
	if ( s_pszStopped )
		ctx->Abort();	// not an exception: a script's own catch must not go on
}

static asIScriptContext *RcRequestContext( asIScriptEngine *pEngine, void * )
{
	asIScriptContext *ctx;
	if ( s_Contexts.empty() )
	{
		ctx = pEngine->CreateContext();
		if ( ctx )
			ctx->SetLineCallback( asFUNCTION( RcLine ), NULL, asCALL_CDECL );
	}
	else
	{
		ctx = s_Contexts.back();
		s_Contexts.pop_back();
	}
	if ( !s_nDepth )	// the engine's own call, outside an event: an object's destructor
		RcLimit( RC_CALL_MS );
	return ctx;
}

static void RcReturnContext( asIScriptEngine *, asIScriptContext *ctx, void * )
{
	ctx->Unprepare();
	s_Contexts.push_back( ctx );
}

static void RcSwitchOff( RcScript *p, const char *pszWhy )
{
	p->bOn = false;
	RcSay( "ReCoF scripts: the %s script is switched off until the next map: %s", p->pszName, pszWhy );
}

static RcScript *RcOwner( asIScriptFunction *pFunc )
{
	asIScriptModule *m = pFunc ? pFunc->GetModule() : NULL;
	for ( int i = 0; i < 2; i++ )
	{
		if ( m && s_Script[i].pModule == m )
			return &s_Script[i];
	}
	return NULL;
}

// runs a prepared context and tells what went wrong; pScript NULL for rc_script_check
static bool RcExecute( asIScriptContext *ctx, RcScript *pScript, int ms )
{
	if ( !s_nDepth )
		RcLimit( ms );
	s_nDepth++;
	int r = ctx->Execute();
	s_nDepth--;
	if ( r == asEXECUTION_FINISHED )
		return true;

	if ( r == asEXECUTION_EXCEPTION )
	{
		const char *pszFile = "?";
		int line = ctx->GetExceptionLineNumber( NULL, &pszFile );
		asIScriptFunction *f = ctx->GetExceptionFunction();
		RcSay( "ReCoF scripts: %s (%d): %s, in %s", pszFile ? pszFile : "?", line, s_bNoMemory ? "it uses too much memory" : ctx->GetExceptionString(),
			f ? f->GetDeclaration() : "?" );
		for ( asUINT i = 1; i < ctx->GetCallstackSize() && i < 5; i++ )
		{
			asIScriptFunction *c = ctx->GetFunction( i );
			line = ctx->GetLineNumber( i, NULL, &pszFile );
			if ( c )
				RcSay( "  called from %s (%d), %s", pszFile ? pszFile : "?", line, c->GetDeclaration() );
		}
		if ( pScript && pScript->bOn && ( s_bNoMemory || ++pScript->nErrors >= RC_ERRORS_MAX ) )
			RcSwitchOff( pScript, s_bNoMemory ? "it uses too much memory" : "too many errors" );
		return false;
	}
	if ( r == asEXECUTION_ABORTED )
	{
		const char *pszFile = "?";
		int line = ctx->GetLineNumber( 0, NULL, &pszFile );
		RcSay( "ReCoF scripts: %s (%d): stopped, %s", pszFile ? pszFile : "?", line, s_pszStopped ? s_pszStopped : "by the game" );
		if ( pScript && pScript->bOn )
			RcSwitchOff( pScript, s_pszStopped ? s_pszStopped : "stopped" );
	}
	return false;
}

static void RcRun( RcScript *pScript, asIScriptFunction *pFunc, RcEnt *a, RcEnt *b, const char *pszText, int ms )
{
	if ( !pScript->bOn || !pFunc )
		return;
	if ( s_nDepth >= RC_DEPTH_MAX )
	{
		RcSay( "ReCoF scripts: %s is not run: scripts and triggers call each other without end", pFunc->GetName() );
		return;
	}
	asIScriptContext *ctx = s_pEngine->RequestContext();
	if ( !ctx )
		return;
	RcString text( pszText ? pszText : "" );
	if ( ctx->Prepare( pFunc ) >= 0 )
	{
		if ( pszText )
			ctx->SetArgAddress( 0, &text );
		else
		{
			RcEnt *args[2] = { a, b };
			for ( asUINT i = 0; i < pFunc->GetParamCount() && i < 2; i++ )
				ctx->SetArgObject( i, args[i] );
		}
		RcExecute( ctx, pScript, ms );
	}
	s_pEngine->ReturnContext( ctx );
}

// B606: OnPage(Player@, name, value)
static void RcRunPage( RcScript *pScript, asIScriptFunction *pFunc, RcEnt *player, const std::string &name, const std::string &value )
{
	if ( !pScript->bOn || !pFunc || s_nDepth >= RC_DEPTH_MAX )
		return;
	asIScriptContext *ctx = s_pEngine->RequestContext();
	if ( !ctx )
		return;
	RcString n( name.c_str() ), v( value.c_str() );
	if ( ctx->Prepare( pFunc ) >= 0 )
	{
		ctx->SetArgObject( 0, player );
		ctx->SetArgAddress( 1, &n );
		ctx->SetArgAddress( 2, &v );
		RcExecute( ctx, pScript, RC_CALL_MS );
	}
	s_pEngine->ReturnContext( ctx );
}

static void RcFire( int iEvent, RcEnt *a, RcEnt *b, const char *pszText, int ms = RC_CALL_MS )
{
	for ( int i = 1; i >= 0; i-- )	// the campaign's script first, then the map's
		RcRun( &s_Script[i], s_Script[i].pEvent[iEvent], a, b, pszText, ms );
}

//-----------------------------------------------------------------------------
// loading
//-----------------------------------------------------------------------------
const char *RcCampaignFolder( void )
{
	const char *psz = CVAR_GET_STRING( "rc_campaign" );
	return psz ? psz : "";
}

// a path inside the scripts folder: letters, digits, _ - . and / only, no parent folder, ending in .as
static bool RcPathOk( const std::string &s )
{
	if ( s.length() < 4 || s.length() > 120 || s[0] == '/' || s.find( ".." ) != std::string::npos || s.compare( s.length() - 3, 3, ".as" ) )
		return false;
	for ( size_t i = 0; i < s.length(); i++ )
	{
		unsigned char c = (unsigned char)s[i];
		if ( !isalnum( c ) && c != '_' && c != '-' && c != '.' && c != '/' )
			return false;
	}
	return true;
}

static bool RcFolderOk( const std::string &s )
{
	if ( s.empty() || s.length() > 63 || s[0] == '/' || s.find( ".." ) != std::string::npos )
		return false;
	for ( size_t i = 0; i < s.length(); i++ )
	{
		if ( (unsigned char)s[i] < ' ' || s[i] == '\\' || s[i] == ':' )
			return false;
	}
	return true;
}

static std::string RcFolderPath( const std::string &folder, const char *pszIn )
{
	char szGame[256];
	GET_GAME_DIR( szGame );
	return std::string( szGame ) + "/custom/" + folder + "/" + pszIn;
}

static bool RcExists( const std::string &path )
{
	FILE *f = fopen( path.c_str(), "rb" );
	if ( f )
		fclose( f );
	return f != NULL;
}

struct RcSource
{
	std::string				base;	// the campaign's scripts folder, with a / at its end
	std::set<std::string>	done;
	bool					bBad;
};

// one file into the module, its includes first. The lines of # directives are emptied, so line numbers stay
static void RcAddFile( asIScriptModule *pModule, RcSource &src, const std::string &file, const std::string &from )
{
	if ( src.bBad || src.done.find( RcLow( file.c_str() ) ) != src.done.end() )
		return;
	std::string who = from.empty() ? "" : " (included by " + from + ")";
	if ( !RcPathOk( file ) )
	{
		RcSay( "ReCoF scripts: \"%s\"%s is not a file name scripts can use: letters, digits, _ - . and /, ending in .as", file.c_str(), who.c_str() );
		src.bBad = true;
		return;
	}
	src.done.insert( RcLow( file.c_str() ) );
	if ( (int)src.done.size() > RC_FILES_MAX )
	{
		RcSay( "ReCoF scripts: more than %d files in one script", RC_FILES_MAX );
		src.bBad = true;
		return;
	}
	FILE *f = fopen( ( src.base + file ).c_str(), "rb" );
	if ( !f )
	{
		RcSay( "ReCoF scripts: %s%s is not there", file.c_str(), who.c_str() );
		src.bBad = true;
		return;
	}
	fseek( f, 0, SEEK_END );
	long len = ftell( f );
	fseek( f, 0, SEEK_SET );
	std::string text;
	if ( len >= 0 && len <= RC_FILE_MAX )
	{
		text.resize( len );
		if ( len )
			text.resize( fread( &text[0], 1, len, f ) );
	}
	fclose( f );
	if ( len < 0 || len > RC_FILE_MAX )
	{
		RcSay( "ReCoF scripts: %s is larger than %d KB", file.c_str(), RC_FILE_MAX / 1024 );
		src.bBad = true;
		return;
	}
	if ( text.length() >= 3 && !text.compare( 0, 3, "\xEF\xBB\xBF" ) )
		text.replace( 0, 3, "   " );	// an editor's UTF-8 mark

	// the # lines outside comments and strings, and how deep the brackets go (the compiler calls itself for each)
	enum { CODE, LINE, BLOCK, STR, CHR, HERE } state = CODE;
	bool bStart = true;		// only blanks so far on this line
	int nest = 0, line = 1;
	for ( size_t i = 0; i < text.length(); i++ )
	{
		char c = text[i], d = i + 1 < text.length() ? text[i + 1] : 0;
		if ( c == '\n' )
		{
			line++;
			bStart = true;
			if ( state == LINE || state == STR || state == CHR )
				state = CODE;
			continue;
		}
		if ( state == BLOCK )
		{
			if ( c == '*' && d == '/' )
			{
				state = CODE;
				i++;
			}
			continue;
		}
		if ( state == HERE )
		{
			if ( !text.compare( i, 3, "\"\"\"" ) )
			{
				state = CODE;
				i += 2;
			}
			continue;
		}
		if ( state == STR || state == CHR )
		{
			if ( c == '\\' )
				i++;
			else if ( c == ( state == STR ? '"' : '\'' ) )
				state = CODE;
			continue;
		}
		if ( state == LINE )
			continue;
		if ( c == '/' && d == '/' )
			state = LINE;
		else if ( c == '/' && d == '*' )
		{
			state = BLOCK;
			i++;
		}
		else if ( !text.compare( i, 3, "\"\"\"" ) )
		{
			state = HERE;
			i += 2;
		}
		else if ( c == '"' )
			state = STR;
		else if ( c == '\'' )
			state = CHR;
		else if ( c == '(' || c == '[' || c == '{' )
		{
			if ( ++nest > RC_NEST_MAX )
			{
				RcSay( "ReCoF scripts: %s (%d): more than %d brackets inside each other", file.c_str(), line, RC_NEST_MAX );
				src.bBad = true;
				return;
			}
		}
		else if ( c == ')' || c == ']' || c == '}' )
			nest--;
		else if ( c == '#' && bStart )
		{
			size_t end = text.find( '\n', i );
			if ( end == std::string::npos )
				end = text.length();
			std::string dir = text.substr( i, end - i );
			for ( size_t k = i; k < end; k++ )
			{
				if ( text[k] != '\r' )
					text[k] = ' ';
			}
			char szWord[32] = "", szArg[128] = "";
			int n = 0;
			sscanf( dir.c_str(), "#%31[a-z_]%n", szWord, &n );
			if ( !strcmp( szWord, "include" ) && sscanf( dir.c_str() + n, " \"%127[^\"]\"", szArg ) == 1 )
				RcAddFile( pModule, src, szArg, file );
			else if ( !strcmp( szWord, "recof_api" ) && sscanf( dir.c_str() + n, " %127[0-9]", szArg ) == 1 )
			{
				if ( atoi( szArg ) > RC_SCRIPT_API )
				{
					RcSay( "ReCoF scripts: %s needs a newer ReCoF (script API %s, this one has %d)", file.c_str(), szArg, RC_SCRIPT_API );
					src.bBad = true;
				}
			}
			else
			{
				RcSay( "ReCoF scripts: %s (%d): only #include \"file.as\" and #recof_api 1 are known", file.c_str(), line );
				src.bBad = true;
			}
			if ( src.bBad )
				return;
			i = end - 1;
			bStart = false;
			continue;
		}
		if ( c != ' ' && c != '\t' && c != '\r' )
			bStart = false;
	}
	if ( pModule->AddScriptSection( file.c_str(), text.c_str(), text.length() ) < 0 )
		src.bBad = true;
}

static void RcMessage( const asSMessageInfo *m, void * )
{
	static const char *s_pszType[] = { "error", "warning", "note" };
	if ( m->type == asMSGTYPE_ERROR )
		s_nCheckErrors++;
	RcSay( "ReCoF scripts: %s (%d, %d): %s: %s", m->section && m->section[0] ? m->section : "script", m->row, m->col, s_pszType[m->type], m->message );
}

static bool RcEngineStart( void )
{
	if ( s_pEngine )
		return true;
	asSetGlobalMemoryFunctions( RcScriptAlloc, RcScriptFree );
	s_pEngine = asCreateScriptEngine();
	if ( !s_pEngine )
		return false;
	s_pEngine->SetMessageCallback( asFUNCTION( RcMessage ), NULL, asCALL_CDECL );
	s_pEngine->SetContextCallbacks( RcRequestContext, RcReturnContext );
	s_pEngine->SetEngineProperty( asEP_INIT_GLOBAL_VARS_AFTER_BUILD, 0 );	// they run below, with the time limit
	s_pEngine->SetEngineProperty( asEP_MAX_STACK_SIZE, 512 * 1024 );
	s_pEngine->SetEngineProperty( asEP_MAX_NESTED_CALLS, 32 );
	s_pEngine->SetEngineProperty( asEP_MAX_CALL_STACK_SIZE, 2000 );
	s_pEngine->SetEngineProperty( asEP_SCRIPT_SCANNER, 0 );		// ASCII identifiers
	s_pEngine->SetEngineProperty( asEP_DISALLOW_EMPTY_LIST_ELEMENTS, 1 );
	RegisterScriptArray( s_pEngine, true );
	CScriptArray::SetMemoryFunctions( RcArrayAlloc, RcScriptFree );
	RcScriptRegisterString( s_pEngine );
	RegisterScriptMath( s_pEngine );
	RcScriptRegisterApi( s_pEngine );
	return true;
}

// compiles folder's scripts/<file> into a module; NULL when it does not
static asIScriptModule *RcBuild( const std::string &folder, const std::string &file, const char *pszModule )
{
	asIScriptModule *m = s_pEngine->GetModule( pszModule, asGM_ALWAYS_CREATE );
	if ( !m )
		return NULL;
	RcSource src;
	src.base = RcFolderPath( folder, "scripts/" );
	src.bBad = false;
	RcAddFile( m, src, file, "" );
	if ( src.bBad || m->Build() < 0 )
	{
		m->Discard();
		return NULL;
	}
	return m;
}

static void RcLoad( RcScript *p, const std::string &folder, const std::string &file )
{
	if ( !RcExists( RcFolderPath( folder, "scripts/" ) + file ) )
		return;
	p->pModule = RcBuild( folder, file, p->pszName );
	if ( !p->pModule )
	{
		RcSay( "ReCoF scripts: scripts/%s has errors and does not run", file.c_str() );
		return;
	}
	p->bOn = true;
	for ( int i = 0; i < EV_COUNT; i++ )
	{
		p->pEvent[i] = p->pModule->GetFunctionByDecl( s_pszEvents[i][1] );
		if ( !p->pEvent[i] && p->pModule->GetFunctionByName( s_pszEvents[i][0] ) )
			RcSay( "ReCoF scripts: scripts/%s: %s is not called, it has to be %s", file.c_str(), s_pszEvents[i][0], s_pszEvents[i][1] );
	}
	asIScriptContext *ctx = s_pEngine->RequestContext();
	RcLimit( RC_START_MS );
	s_nDepth++;
	int r = p->pModule->ResetGlobalVars( ctx );
	s_nDepth--;
	if ( r < 0 )
	{
		if ( ctx->GetState() == asEXECUTION_EXCEPTION )
			RcSay( "ReCoF scripts: scripts/%s: %s, in a variable's first value", file.c_str(), ctx->GetExceptionString() );
		RcSwitchOff( p, s_pszStopped ? s_pszStopped : "a variable's first value failed" );
	}
	s_pEngine->ReturnContext( ctx );
	if ( p->bOn )
		RcSay( "ReCoF scripts: scripts/%s runs", file.c_str() );
}

//-----------------------------------------------------------------------------
// the level
//-----------------------------------------------------------------------------
void RcScript_WorldRestored( void )
{
	s_bRestored = true;
}

void RcScript_LevelEnd( void )
{
	s_bRunning = s_bActive = s_bLoading = false;
	for ( size_t i = 0; i < s_Timers.size(); i++ )
		s_Timers[i].pFunc->Release();
	s_Timers.clear();
	for ( size_t i = 0; i < s_Events.size(); i++ )
	{
		if ( s_Events[i].a )
			s_Events[i].a->Release();
		if ( s_Events[i].b )
			s_Events[i].b->Release();
	}
	s_Events.clear();
	RcForgetEntities();	// before the modules go: their destructors find only entities that are gone
	for ( int i = 0; i < 2; i++ )
	{
		RcScript &s = s_Script[i];
		if ( s.pModule )
			s.pModule->Discard();
		s.pModule = NULL;
		s.bOn = false;
		s.nErrors = 0;
		memset( s.pEvent, 0, sizeof( s.pEvent ) );
	}
	if ( s_pEngine )
		s_pEngine->GarbageCollect( asGC_FULL_CYCLE );
	RcForgetEntities();
	s_Models.clear();
	s_Sounds.clear();
	s_Classes.clear();
	s_Kept.clear();
	s_nKept = 0;
	s_nMessages = 0;
	s_bLateSaid = false;
}

void RcScript_LevelStart( edict_t *pEdicts, int nEdicts )
{
	bool bRestored = s_bRestored;
	s_bRestored = false;
	memset( s_bWasAlive, 0, sizeof( s_bWasAlive ) );

	std::string folder = RcCampaignFolder(), map = RcLow( STRING( gpGlobals->mapname ) );
	if ( !RcFolderOk( folder ) || !RcExists( RcFolderPath( folder, "maps/" ) + map + ".bsp" ) )
		return;
	std::string file = "maps/" + map + ".as";
	std::string base = RcFolderPath( folder, "scripts/" );
	if ( !RcExists( base + "main.as" ) && !RcExists( base + file ) )
		return;
	if ( !RcEngineStart() )
		return;

	s_bLoading = true;
	RcLoad( &s_Script[1], folder, "main.as" );
	RcLoad( &s_Script[0], folder, file );
	s_bRunning = s_Script[0].bOn || s_Script[1].bOn;
	if ( s_bRunning )
	{
		for ( int i = 0; i < nEdicts; i++ )
		{
			if ( !pEdicts[i].free && pEdicts[i].pvPrivateData && pEdicts[i].v.classname )
				RcScript_NoteClass( STRING( pEdicts[i].v.classname ) );
		}
		RcFire( EV_PRECACHE, NULL, NULL, NULL, RC_START_MS );
		RcFire( bRestored ? EV_RESTORE : EV_START, NULL, NULL, NULL, RC_START_MS );
	}
	s_bLoading = false;
	s_bActive = true;	// from here on an asset is too late
}

//-----------------------------------------------------------------------------
// events and timers
//-----------------------------------------------------------------------------
static bool RcWants( int iEvent )
{
	return s_bRunning && ( s_Script[0].pEvent[iEvent] || s_Script[1].pEvent[iEvent] );
}

// the game is in the middle of something (a blow, a use): the script hears of it at the next frame
static void RcQueue( int iEvent, CBaseEntity *a, CBaseEntity *b )
{
	if ( !RcWants( iEvent ) || s_Events.size() >= RC_EVENTS_MAX )
		return;
	RcEvent e;
	e.iEvent = iEvent;
	e.a = RcScriptWrap( a );
	e.b = RcScriptWrap( b );
	if ( e.a )
		e.a->AddRef();
	if ( e.b )
		e.b->AddRef();
	s_Events.push_back( e );
}

void RcScript_MonsterKilled( CBaseEntity *pMonster, entvars_t *pevAttacker )
{
	if ( s_bRunning && ( pMonster->pev->flags & FL_MONSTER ) )
		RcQueue( EV_KILLED, pMonster, pevAttacker && !FNullEnt( pevAttacker ) ? CBaseEntity::Instance( pevAttacker ) : NULL );
}

// B606: a player's page sent something (the console command rc_page, which its page's "send" action types): the script
// hears of it at the next frame. A page is the player's own game, so what it sends is checked: short words, a few a
// second, and only while scripts run
void RcScript_PageEvent( CBasePlayer *pPlayer, const char *pszName, const char *pszValue )
{
	static float s_flSecond[33];
	static int s_nInSecond[33];
	if ( !pPlayer || !RcWants( EV_PAGE ) || s_Events.size() >= RC_EVENTS_MAX )
		return;
	int i = pPlayer->entindex();
	if ( i < 1 || i > 32 )
		return;
	if ( gpGlobals->time - s_flSecond[i] >= 1 || gpGlobals->time < s_flSecond[i] )
	{
		s_flSecond[i] = gpGlobals->time;
		s_nInSecond[i] = 0;
	}
	if ( ++s_nInSecond[i] > 20 )
		return;
	std::string name = pszName ? pszName : "", value = pszValue ? pszValue : "";
	if ( name.empty() || name.length() > 31 || value.length() > 255 )
		return;
	for ( size_t k = 0; k < name.length(); k++ )
	{
		if ( !isalnum( (unsigned char)name[k] ) && name[k] != '_' && name[k] != '-' && name[k] != '.' )
			return;
	}
	for ( size_t k = 0; k < value.length(); k++ )
	{
		if ( (unsigned char)value[k] < ' ' )
			return;
	}
	RcEvent e;
	e.iEvent = EV_PAGE;
	e.a = RcScriptWrap( pPlayer );
	e.b = NULL;
	if ( !e.a )
		return;
	e.a->AddRef();
	e.name = name;
	e.value = value;
	s_Events.push_back( e );
}

void RcScript_PlayerUse( CBasePlayer *pPlayer, CBaseEntity *pUsed )
{
	if ( s_bRunning )
		RcQueue( EV_USE, pPlayer, pUsed );
}

void RcScript_LevelChange( const char *pszMap )
{
	if ( RcWants( EV_LEVEL ) )
		RcFire( EV_LEVEL, NULL, NULL, pszMap );
}

int RcTimerAdd( asIScriptFunction *pFunc, float flSeconds, bool bRepeat )
{
	asIScriptContext *ctx = asGetActiveContext();
	RcScript *pScript = ctx ? RcOwner( ctx->GetFunction( 0 ) ) : NULL;
	if ( !pFunc || !pScript )
		return 0;
	if ( s_Timers.size() >= RC_TIMERS_MAX )
	{
		RcThrow( "more than %d timers", RC_TIMERS_MAX );
		return 0;
	}
	if ( !( flSeconds >= 0.01f ) )	// not a number too
		flSeconds = 0.01f;
	RcTimer t;
	t.id = ++s_nTimerId;
	t.pFunc = pFunc;
	pFunc->AddRef();
	t.flNext = gpGlobals->time + flSeconds;
	t.flEvery = bRepeat ? flSeconds : 0;
	t.pScript = pScript;
	s_Timers.push_back( t );
	return t.id;
}

void RcTimerStop( int id )
{
	for ( size_t i = 0; i < s_Timers.size(); i++ )
	{
		if ( s_Timers[i].id == id )
		{
			s_Timers[i].pFunc->Release();
			s_Timers.erase( s_Timers.begin() + i );
			return;
		}
	}
}

void RcScript_Frame( void )
{
	if ( !s_bRunning )
		return;
	s_nMessages = 0;

	// players who came in, came back or died since the last frame
	for ( int i = 1; i <= gpGlobals->maxClients && i < 33; i++ )
	{
		CBaseEntity *pEnt = UTIL_PlayerByIndex( i );
		bool bIn = pEnt && pEnt->IsPlayer() && pEnt->pev->fuser4 == 0;
		bool bAlive = bIn && pEnt->IsAlive() && pEnt->pev->deadflag == DEAD_NO;
		if ( bAlive != s_bWasAlive[i] )
		{
			s_bWasAlive[i] = bAlive;
			if ( bAlive )
				RcQueue( EV_SPAWN, pEnt, NULL );
			else if ( bIn )
				RcQueue( EV_DEATH, pEnt, NULL );
		}
	}

	std::vector<RcEvent> events;
	events.swap( s_Events );
	for ( size_t i = 0; i < events.size(); i++ )
	{
		if ( events[i].iEvent == EV_PAGE )
		{
			for ( int k = 1; k >= 0; k-- )	// the campaign's script first, then the map's
				RcRunPage( &s_Script[k], s_Script[k].pEvent[EV_PAGE], events[i].a, events[i].name, events[i].value );
		}
		else
			RcFire( events[i].iEvent, events[i].a, events[i].b, NULL );
		if ( events[i].a )
			events[i].a->Release();
		if ( events[i].b )
			events[i].b->Release();
	}

	// each timer that is due, once a frame: a timer's function may stop and add timers
	std::vector<int> due;
	for ( size_t i = 0; i < s_Timers.size(); i++ )
	{
		if ( s_Timers[i].flNext <= gpGlobals->time )
			due.push_back( s_Timers[i].id );
	}
	for ( size_t k = 0; k < due.size(); k++ )
	{
		for ( size_t i = 0; i < s_Timers.size(); i++ )
		{
			if ( s_Timers[i].id != due[k] )
				continue;
			RcTimer t = s_Timers[i];
			t.pFunc->AddRef();
			if ( t.flEvery > 0 )
				s_Timers[i].flNext = gpGlobals->time + t.flEvery;
			else
				RcTimerStop( t.id );
			RcRun( t.pScript, t.pFunc, NULL, NULL, NULL, RC_CALL_MS );
			t.pFunc->Release();
			break;
		}
	}
	s_pEngine->GarbageCollect( asGC_ONE_STEP );
}

//-----------------------------------------------------------------------------
// trigger_script
//-----------------------------------------------------------------------------
bool RcScript_Call( const char *pszFunction, CBaseEntity *pActivator, CBaseEntity *pCaller )
{
	if ( !s_bRunning )
	{
		RcSay( "ReCoF scripts: a trigger_script wants %s, but this map has no script that runs", pszFunction );
		return false;
	}
	for ( int i = 0; i < 2; i++ )
	{
		RcScript &s = s_Script[i];
		asIScriptFunction *f = s.bOn ? s.pModule->GetFunctionByName( pszFunction ) : NULL;
		if ( !f )
			continue;
		CBaseEntity *pArgs[2] = { pActivator, pCaller };
		RcEnt *e[2] = { NULL, NULL };
		bool bOk = f->GetParamCount() <= 2;
		for ( asUINT p = 0; p < f->GetParamCount() && bOk; p++ )
		{
			int type = 0;
			f->GetParam( p, &type );
			asITypeInfo *t = s_pEngine->GetTypeInfoById( type );
			bool bPlayer = t && !strcmp( t->GetName(), "Player" );
			bOk = ( type & asTYPEID_OBJHANDLE ) && ( bPlayer || ( t && !strcmp( t->GetName(), "Entity" ) ) );
			if ( bOk && pArgs[p] && ( !bPlayer || pArgs[p]->IsPlayer() ) )
				e[p] = RcScriptWrap( pArgs[p] );
		}
		if ( !bOk )
		{
			RcSay( "ReCoF scripts: trigger_script cannot call %s: it has to take nothing, (Player@ who) or (Entity@ activator, Entity@ caller)",
				f->GetDeclaration() );
			return false;
		}
		for ( int k = 0; k < 2; k++ )
		{
			if ( e[k] )
				e[k]->AddRef();
		}
		RcRun( &s, f, e[0], e[1], NULL, RC_CALL_MS );
		for ( int k = 0; k < 2; k++ )
		{
			if ( e[k] )
				e[k]->Release();
		}
		return true;
	}
	RcSay( "ReCoF scripts: a trigger_script wants %s, which no script that runs has", pszFunction );
	return false;
}

// trigger_script: fired by its name like any other entity, it calls the function its "function" key names. Flag 1:
// only once
class CTriggerScript : public CPointEntity
{
public:
	void KeyValue( KeyValueData *pkvd )
	{
		if ( FStrEq( pkvd->szKeyName, "function" ) )
		{
			pev->message = ALLOC_STRING( pkvd->szValue );
			pkvd->fHandled = TRUE;
		}
		else
			CPointEntity::KeyValue( pkvd );
	}
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
	{
		if ( !pev->message || ( ( pev->spawnflags & 1 ) && pev->iuser1 ) )
			return;
		pev->iuser1 = 1;
		RcScript_Call( STRING( pev->message ), pActivator, pCaller );
	}
};
LINK_ENTITY_TO_CLASS( trigger_script, CTriggerScript );

//-----------------------------------------------------------------------------
// the Store in the saves: rows after the global states, only when there are any, so a save without scripts is as before
//-----------------------------------------------------------------------------
struct RcStoreHead
{
	int count;
};
struct RcStoreRow
{
	char key[32];
	char value[128];
};
static TYPEDESCRIPTION s_StoreHead[] = { DEFINE_FIELD( RcStoreHead, count, FIELD_INTEGER ) };
static TYPEDESCRIPTION s_StoreRow[] = { DEFINE_ARRAY( RcStoreRow, key, FIELD_CHARACTER, 32 ), DEFINE_ARRAY( RcStoreRow, value, FIELD_CHARACTER, 128 ) };

void RcScript_StoreReset( void )
{
	g_RcStore.clear();
}

void RcScript_StoreSave( CSave &save )
{
	if ( g_RcStore.empty() )
		return;
	RcStoreHead h;
	h.count = (int)g_RcStore.size();
	save.WriteFields( "cRCSTORE", "RCSTORE", &h, s_StoreHead, ARRAYSIZE( s_StoreHead ) );
	for ( std::map<std::string, std::string>::iterator it = g_RcStore.begin(); it != g_RcStore.end(); ++it )
	{
		RcStoreRow r;
		memset( &r, 0, sizeof( r ) );
		RcCopy( r.key, it->first.c_str(), sizeof( r.key ) );
		RcCopy( r.value, it->second.c_str(), sizeof( r.value ) );
		save.WriteFields( "cRCROW", "RCROW", &r, s_StoreRow, ARRAYSIZE( s_StoreRow ) );
	}
}

void RcScript_StoreRestore( CRestore &restore, SAVERESTOREDATA *pSaveData )
{
	g_RcStore.clear();
	if ( !pSaveData || pSaveData->size + 12 > pSaveData->bufferSize )
		return;	// a save without a Store ends here
	RcStoreHead h;
	if ( !restore.ReadFields( "RCSTORE", &h, s_StoreHead, ARRAYSIZE( s_StoreHead ) ) || h.count < 0 || h.count > RC_STORE_MAX )
		return;
	for ( int i = 0; i < h.count && pSaveData->size + 8 <= pSaveData->bufferSize; i++ )
	{
		RcStoreRow r;
		memset( &r, 0, sizeof( r ) );
		if ( !restore.ReadFields( "RCROW", &r, s_StoreRow, ARRAYSIZE( s_StoreRow ) ) )
			return;
		r.key[sizeof( r.key ) - 1] = r.value[sizeof( r.value ) - 1] = 0;
		g_RcStore[r.key] = r.value;
	}
}

//-----------------------------------------------------------------------------
// the authors' commands
//-----------------------------------------------------------------------------
static void RcListFolder( const std::string &path, std::vector<std::string> &out )
{
#ifdef _WIN32
	WIN32_FIND_DATAA fd;
	HANDLE h = FindFirstFileA( ( path + "*.as" ).c_str(), &fd );
	if ( h == INVALID_HANDLE_VALUE )
		return;
	do
	{
		out.push_back( fd.cFileName );
	} while ( FindNextFileA( h, &fd ) );
	FindClose( h );
#else
	DIR *d = opendir( path.c_str() );
	if ( !d )
		return;
	while ( struct dirent *e = readdir( d ) )
	{
		std::string n = e->d_name;
		if ( n.length() > 3 && !n.compare( n.length() - 3, 3, ".as" ) )
			out.push_back( n );
	}
	closedir( d );
#endif
}

// rc_script_check <folder>: compiles every script of a campaign, without playing it
static void RcScriptCheck_f( void )
{
	std::string folder = CMD_ARGC() > 1 ? CMD_ARGV( 1 ) : RcCampaignFolder();
	if ( !RcFolderOk( folder ) )
	{
		RcSay( "usage: rc_script_check <folder in cryoffear/custom>" );
		return;
	}
	if ( !RcEngineStart() )
		return;
	std::vector<std::string> files, maps;
	if ( RcExists( RcFolderPath( folder, "scripts/main.as" ) ) )
		files.push_back( "main.as" );
	RcListFolder( RcFolderPath( folder, "scripts/maps/" ), maps );
	for ( size_t i = 0; i < maps.size(); i++ )
		files.push_back( "maps/" + maps[i] );
	if ( files.empty() )
	{
		RcSay( "ReCoF scripts: custom/%s has no scripts/main.as and no scripts/maps/<map>.as", folder.c_str() );
		return;
	}
	int nBad = 0;
	for ( size_t i = 0; i < files.size(); i++ )
	{
		asIScriptModule *m = RcBuild( folder, files[i], "check" );
		if ( m )
		{
			for ( int e = 0; e < EV_COUNT; e++ )
			{
				if ( !m->GetFunctionByDecl( s_pszEvents[e][1] ) && m->GetFunctionByName( s_pszEvents[e][0] ) )
					RcSay( "ReCoF scripts: %s: %s is not called, it has to be %s", files[i].c_str(), s_pszEvents[e][0], s_pszEvents[e][1] );
			}
			m->Discard();
		}
		else
			nBad++;
		RcSay( "%s  %s", m ? "ok    " : "ERRORS", files[i].c_str() );
	}
	RcSay( "ReCoF scripts: %d of %d files are ok", (int)files.size() - nBad, (int)files.size() );
}

// rc_script_api: the list of everything scripts can use, from what is registered, as cryoffear/as.predefined (the
// AngelScript extension of VS Code reads it for completion) and cryoffear/script-api.md (docs/script-api.md is made
// with it)
static void RcScriptApi_f( void )
{
	if ( !RcEngineStart() )
		return;
	char szGame[256];
	GET_GAME_DIR( szGame );
	std::string pre = std::string( szGame ) + "/as.predefined", md = std::string( szGame ) + "/script-api.md";
	FILE *f = fopen( pre.c_str(), "wb" );
	FILE *g = fopen( md.c_str(), "wb" );
	if ( !f || !g )
	{
		if ( f )
			fclose( f );
		if ( g )
			fclose( g );
		RcSay( "ReCoF scripts: could not write %s", pre.c_str() );
		return;
	}

	fprintf( f, "// ReCoF script API %d, written by rc_script_api. For the editor only: the game does not read it.\n\n", RC_SCRIPT_API );
	for ( asUINT i = 0; i < s_pEngine->GetFuncdefCount(); i++ )
	{
		asITypeInfo *t = s_pEngine->GetFuncdefByIndex( i );
		if ( t && t->GetFuncdefSignature() && !strcmp( t->GetName(), "TimerFunc" ) )
			fprintf( f, "funcdef %s;\n\n", t->GetFuncdefSignature()->GetDeclaration() );
	}
	for ( asUINT i = 0; i < s_pEngine->GetObjectTypeCount(); i++ )
	{
		asITypeInfo *t = s_pEngine->GetObjectTypeByIndex( i );
		std::string name = t->GetName();
		if ( t->GetSubTypeCount() )
			name += "<T>";
		fprintf( f, "class %s\n{\n", name.c_str() );
		for ( asUINT b = 0; b < t->GetBehaviourCount(); b++ )
		{
			asEBehaviours e;
			asIScriptFunction *fn = t->GetBehaviourByIndex( b, &e );
			if ( e == asBEHAVE_CONSTRUCT )
			{
				std::string d = fn->GetDeclaration( false, false, true );
				size_t p = d.find( '(' );
				fprintf( f, "\t%s%s;\n", t->GetName(), p == std::string::npos ? "()" : d.substr( p ).c_str() );
			}
		}
		for ( asUINT p = 0; p < t->GetPropertyCount(); p++ )
			fprintf( f, "\t%s;\n", t->GetPropertyDeclaration( p ) );
		for ( asUINT m = 0; m < t->GetMethodCount(); m++ )
		{
			std::string d = t->GetMethodByIndex( m )->GetDeclaration( false, false, true );
			if ( d.find( "::less" ) != std::string::npos || d.find( " opFor" ) != std::string::npos )
				continue;	// not for an editor
			size_t p;
			while ( ( p = d.find( "T[]" ) ) != std::string::npos )
				d.replace( p, 3, "array<T>" );
			fprintf( f, "\t%s;\n", d.c_str() );
		}
		fprintf( f, "}\n\n" );
	}
	for ( asUINT i = 0; i < s_pEngine->GetGlobalFunctionCount(); i++ )
	{
		asIScriptFunction *fn = s_pEngine->GetGlobalFunctionByIndex( i );
		std::string ns = fn->GetNamespace() ? fn->GetNamespace() : "";
		if ( ns.empty() )
			fprintf( f, "%s;\n", fn->GetDeclaration( false, false, true ) );
		else
			fprintf( f, "namespace %s { %s; }\n", ns.c_str(), fn->GetDeclaration( false, false, true ) );
	}
	fclose( f );

	fprintf( g, "# Script API\n\nEverything a campaign's scripts can call, script API %d. The game writes this page itself (`rc_script_api` in the console), so it always matches what is there. How scripts work, with examples, is in [scripting.md](scripting.md).\n\n", RC_SCRIPT_API );
	fprintf( g, "## Events\n\nFunctions you write; the game calls them when it is time.\n\n| Event | When |\n|---|---|\n" );
	static const char *s_pszWhen[EV_COUNT] =
	{
		"The map is loading, every time: the only place for `PrecacheSound`, `PrecacheModel` and `PrecacheEntity`.",
		"The map starts for the first time. No player is in yet.",
		"The map comes from a save, or the player came back to it: its entities are as they were left. Start your timers again here.",
		"A player comes in, or comes back after dying.",
		"A player died.",
		"A monster was killed. Its body may be gone already (`monster.valid`); its name and class can still be read. `killer` is null when nobody did it.",
		"A player pressed the use key on something: a button, a door, an item.",
		"The game leaves for another map. The last chance to write to the Store.",
		"A player's page (`OpenPage`) sent something: a button's `send name value`, or `closed` with the page's name when the player closed it with Escape. Check what it says: a page is the player's own game.",
	};
	for ( int i = 0; i < EV_COUNT; i++ )
		fprintf( g, "| `%s` | %s |\n", s_pszEvents[i][1], s_pszWhen[i] );
	std::string last;
	for ( size_t i = 0; i < g_RcDocs.size(); i++ )
	{
		const RcDoc &d = g_RcDocs[i];
		if ( d.group != last )
		{
			last = d.group;
			fprintf( g, "\n## %s\n\n| Call | What it does |\n|---|---|\n", last.c_str() );
		}
		std::string decl = d.decl;
		if ( !d.ns.empty() )	// the name is the last word before the bracket
		{
			size_t p = decl.find( '(' ), s = decl.rfind( ' ', p );
			decl.insert( s == std::string::npos ? 0 : s + 1, d.ns + "::" );
		}
		size_t prop;
		while ( ( prop = decl.find( "@+" ) ) != std::string::npos )
			decl.erase( prop + 1, 1 );
		std::string type = d.type.empty() ? "" : "**" + d.type + "** ";
		fprintf( g, "| %s`%s` | %s |\n", type.c_str(), decl.c_str(), d.doc.c_str() );
	}
	fprintf( g, "\n## Numbers\n\nAngelScript's own math functions are there too: `sin`, `cos`, `tan`, `asin`, `acos`, `atan`, `atan2`, `sqrt`, `pow`, `log`, `log10`, `ceil`, `floor`, `abs`, `fraction`, for `float` and `double` (angles in radians).\n" );
	fclose( g );
	RcSay( "ReCoF scripts: written %s and %s", pre.c_str(), md.c_str() );
}

void RcScript_Init( void )
{
	g_engfuncs.pfnAddServerCommand( "rc_script_check", RcScriptCheck_f );
	g_engfuncs.pfnAddServerCommand( "rc_script_api", RcScriptApi_f );
}
