// Runs campaign scripts in the real hl.dll without the game (tools/script_test.py): an engine of stand-ins, just enough
// for the game DLL to start a map, keep entities and print. Each script of scripts/maps is a map of the test campaign;
// its "// expect: text" lines have to show up in the console, its "// never: text" lines must not.
#include "extdll.h"
#include <stdio.h>
#include <string>
#include <vector>
#include <map>
#include <set>

#define EDICTS 600
static edict_t g_Ed[EDICTS];
static int g_nEd = 33;
static globalvars_t g_Gl;
static std::string g_Out;
static std::map<std::string, void ( * )( void )> g_Cmd;
static std::vector<std::string> g_Arg;
static HMODULE g_hDll;
static bool g_bActive;
static std::set<std::string> g_Asset;
static int g_nText, g_nBad, g_nOk;

struct Cv { std::string v; float f; };
static std::map<std::string, cvar_t *> g_Cv;
static cvar_t *Var( const char *n )
{
	std::map<std::string, cvar_t *>::iterator i = g_Cv.find( n );
	if ( i != g_Cv.end() )
		return i->second;
	cvar_t *c = (cvar_t *)calloc( 1, sizeof( cvar_t ) );
	c->name = _strdup( n );
	c->string = _strdup( "" );
	g_Cv[n] = c;
	return c;
}
static void SetS( const char *n, const char *v ) { cvar_t *c = Var( n ); c->string = _strdup( v ); c->value = (float)atof( v ); }
static void SetF( const char *n, float f ) { char s[32]; sprintf( s, "%g", f ); SetS( n, s ); }

static int Zero( void ) { return 0; }
static float ZeroF( void ) { return 0; }
static const char *Empty( void ) { return ""; }
static void Print( const char *s ) { g_Out += s; if ( getenv( "VERBOSE" ) ) fputs( s, stdout ); }
static void Alert( ALERT_TYPE, char *f, ... ) { char s[2048]; va_list a; va_start( a, f ); _vsnprintf( s, 2047, f, a ); va_end( a ); s[2047] = 0; if ( getenv( "VERBOSE" ) ) fputs( s, stdout ); }
static void Reg( cvar_t *c ) { c->string = _strdup( c->string ); c->value = (float)atof( c->string ); g_Cv[c->name] = c; }
static float GetF( const char *n ) { return Var( n )->value; }
static const char *GetS( const char *n ) { return Var( n )->string; }
static void Check( const char *what, bool ok ) { if ( ok ) g_nOk++; else { g_nBad++; printf( "FAILED %s\n", what ); } }
static int One( void ) { return 1; }
static int Alloc( const char *s ) { char *d = (char *)malloc( strlen( s ) + 1 ), *o = d; for ( ; *s; s++ ) { if ( *s == '\\' && s[1] == 'n' ) { *o++ = '\n'; s++; } else *o++ = *s; } *o = 0; return (int)d - (int)g_Gl.pStringBase; }
static const char *Str( int i ) { return g_Gl.pStringBase + i; }
static int Index( const edict_t *e ) { return e ? (int)( e - g_Ed ) : 0; }
static edict_t *ByIndex( int i ) { return i >= 0 && i < EDICTS ? &g_Ed[i] : NULL; }
static edict_t *ByOffset( int o ) { return (edict_t *)( (char *)g_Ed + o ); }
static int Offset( const edict_t *e ) { return (int)( (char *)e - (char *)g_Ed ); }
static entvars_t *VarsOf( edict_t *e ) { return &e->v; }
static void *Priv( edict_t *e, long n ) { e->pvPrivateData = calloc( 1, n ); return e->pvPrivateData; }
static void *PrivOf( edict_t *e ) { return e->pvPrivateData; }
static edict_t *Clear( int i )
{
	int serial = g_Ed[i].serialnumber + 1;
	memset( &g_Ed[i], 0, sizeof( edict_t ) );
	g_Ed[i].serialnumber = serial;
	g_Ed[i].v.pContainingEntity = &g_Ed[i];
	return &g_Ed[i];
}
static edict_t *Create( void )
{
	for ( int i = 33; i < EDICTS; i++ )
	{
		if ( i >= g_nEd || g_Ed[i].free )
		{
			if ( i >= g_nEd )
				g_nEd = i + 1;
			return Clear( i );
		}
	}
	puts( "ENGINE STOP: no free edicts" );
	exit( 3 );
}
static void Remove( edict_t *e ) { e->free = TRUE; e->serialnumber++; e->pvPrivateData = NULL; }
static bool Link( edict_t *e, const char *cls )
{
	typedef void ( *Ent_t )( entvars_t * );
	Ent_t f = (Ent_t)GetProcAddress( g_hDll, cls );
	if ( !f )
		return false;
	e->v.classname = Alloc( cls );
	f( &e->v );
	return true;
}
static edict_t *Named( int s ) { edict_t *e = Create(); if ( Link( e, Str( s ) ) ) return e; Remove( e ); return NULL; }
static edict_t *FindStr( edict_t *from, const char *field, const char *val )
{
	for ( int i = from ? Index( from ) + 1 : 0; i < g_nEd; i++ )
	{
		edict_t *e = &g_Ed[i];
		if ( e->free || !e->pvPrivateData )
			continue;
		int s = !strcmp( field, "classname" ) ? e->v.classname : !strcmp( field, "targetname" ) ? e->v.targetname : 0;
		if ( s && !strcmp( Str( s ), val ) )
			return e;
	}
	return g_Ed;
}
static edict_t *Sphere( edict_t *from, const float *o, float r )
{
	for ( int i = from ? Index( from ) + 1 : 1; i < g_nEd; i++ )
	{
		edict_t *e = &g_Ed[i];
		Vector d = e->v.origin - Vector( o[0], o[1], o[2] );
		if ( !e->free && e->pvPrivateData && d.Length() <= r )
			return e;
	}
	return g_Ed;
}
static void Origin( edict_t *e, const float *o ) { e->v.origin = Vector( o[0], o[1], o[2] ); }
static void Size( edict_t *, const float *, const float * ) {}
static void Trace( const float *, const float *b, int, edict_t *, TraceResult *t ) { memset( t, 0, sizeof( *t ) ); t->flFraction = 1; t->vecEndPos = Vector( b[0], b[1], b[2] ); t->pHit = g_Ed; }
static void TraceH( const float *a, const float *b, int n, int, edict_t *s, TraceResult *t ) { Trace( a, b, n, s, t ); }
static void Vecs( const float * ) { g_Gl.v_forward = Vector( 1, 0, 0 ); g_Gl.v_right = Vector( 0, -1, 0 ); g_Gl.v_up = Vector( 0, 0, 1 ); }
static int Asset( char *s )
{
	if ( g_bActive && !g_Asset.count( s ) )
	{
		printf( "ENGINE STOP: late precache of %s\n", s );
		exit( 3 );
	}
	g_Asset.insert( s );
	return 1;
}
static int ModelIdx( const char *s ) { if ( !g_Asset.count( s ) ) { printf( "ENGINE STOP: model index of %s\n", s ); exit( 3 ); } return 1; }
static void Model( edict_t *e, const char *m ) { e->v.model = (int)m - (int)g_Gl.pStringBase; e->v.modelindex = 1; }
static void AddCmd( char *n, void ( *f )( void ) ) { g_Cmd[n] = f; }
static int Argc( void ) { return (int)g_Arg.size(); }
static const char *Argv( int i ) { return i < (int)g_Arg.size() ? g_Arg[i].c_str() : ""; }
static void GameDir( char *s ) { strcpy( s, "cryoffear" ); }
static byte *Load( char *n, int *len )
{
	std::string t[2] = { std::string( "cryoffear/custom/" ) + GetS( "rc_campaign" ) + "/" + n, std::string( "cryoffear/" ) + n };
	for ( int i = 0; i < 2; i++ )
	{
		FILE *f = fopen( t[i].c_str(), "rb" );
		if ( !f )
			continue;
		byte *b = (byte *)calloc( 1, 65536 );
		int k = (int)fread( b, 1, 65535, f );
		fclose( f );
		if ( len )
			*len = k;
		return b;
	}
	return NULL;
}
static void FreeF( void *p ) { free( p ); }
static long RandL( long a, long ) { return a; }
static float RandF( float a, float ) { return a; }
static int Count( void ) { return g_nEd; }
static int UserMsg( const char *, int ) { static int n = 64; return ++n; }
static int g_nMsg;
static void MsgBegin( int, int, const float *, edict_t * ) { g_nMsg++; }
static void WStr( const char *s ) { g_Out += std::string( "[sent] " ) + s + "\n"; }
static void Change( char *a, char *b ) { g_Out += std::string( "[changelevel] " ) + a + " " + ( b ? b : "" ) + "\n"; }
static int MapOk( char *s ) { return !strncmp( s, "c_", 2 ) || !strncmp( s, "ok_", 3 ); }
static char *InfoBuf( edict_t * ) { static char s[256] = "\\name\\x"; return s; }
static char *InfoVal( char *, char * ) { static char s[2] = ""; return s; }
static void Sound( edict_t *, int, const char *s, float, float, int, int ) { if ( strcmp( s, "common/null.wav" ) ) g_Out += std::string( "[sound] " ) + s + "\n"; }
static void SrvCmd( char * ) {}
static unsigned short Event( int, const char * ) { return 1; }

static void Table( enginefuncs_t *e )
{
	void **p = (void **)e;
	for ( int i = 0; i < (int)( sizeof( *e ) / sizeof( void * ) ); i++ )
		p[i] = (void *)Zero;
	e->pfnVecToYaw = (float ( * )( const float * ))ZeroF;
	e->pfnTime = ZeroF;
	e->pfnTraceTexture = (const char *( * )( edict_t *, const float *, const float * ))Empty;
	e->pfnCmd_Args = Empty;
	e->pfnGetPhysicsKeyValue = (const char *( * )( const edict_t *, const char * ))Empty;
	e->pfnGetPhysicsInfoString = (const char *( * )( const edict_t * ))Empty;
	e->pfnGetPlayerAuthId = (const char *( * )( edict_t * ))Empty;
	e->pfnPrecacheModel = Asset; e->pfnPrecacheSound = Asset; e->pfnSetModel = Model; e->pfnModelIndex = ModelIdx;
	e->pfnSetSize = Size; e->pfnChangeLevel = Change; e->pfnFindEntityByString = FindStr; e->pfnFindEntityInSphere = Sphere;
	e->pfnMakeVectors = Vecs; e->pfnCreateEntity = Create; e->pfnRemoveEntity = Remove; e->pfnCreateNamedEntity = Named;
	e->pfnSetOrigin = Origin; e->pfnTraceLine = Trace; e->pfnTraceHull = TraceH; e->pfnEmitSound = Sound;
	e->pfnMessageBegin = MsgBegin; e->pfnWriteString = WStr; e->pfnCVarRegister = Reg; e->pfnCvar_RegisterVariable = Reg;
	e->pfnCVarGetFloat = GetF; e->pfnCVarGetString = GetS; e->pfnCVarSetFloat = SetF; e->pfnCVarSetString = SetS;
	e->pfnCVarGetPointer = Var; e->pfnAlertMessage = Alert; e->pfnPvAllocEntPrivateData = Priv; e->pfnPvEntPrivateData = PrivOf;
	e->pfnSzFromIndex = Str; e->pfnAllocString = Alloc; e->pfnGetVarsOfEnt = VarsOf; e->pfnPEntityOfEntOffset = ByOffset;
	e->pfnEntOffsetOfPEntity = Offset; e->pfnIndexOfEdict = Index; e->pfnPEntityOfEntIndex = ByIndex; e->pfnRegUserMsg = UserMsg;
	e->pfnServerPrint = Print; e->pfnCmd_Argc = Argc; e->pfnCmd_Argv = Argv; e->pfnRandomLong = RandL; e->pfnRandomFloat = RandF;
	e->pfnLoadFileForMe = Load; e->pfnFreeFile = FreeF; e->pfnGetGameDir = GameDir; e->pfnNumberOfEntities = Count;
	e->pfnIsMapValid = MapOk; e->pfnIsDedicatedServer = One; e->pfnAddServerCommand = AddCmd; e->pfnGetInfoKeyBuffer = InfoBuf;
	e->pfnInfoKeyValue = InfoVal; e->pfnServerCommand = SrvCmd; e->pfnPrecacheEvent = Event;
}

static DLL_FUNCTIONS g_F;
static void Cmd( const char *a, const char *b = NULL )
{
	g_Arg.clear();
	g_Arg.push_back( a );
	if ( b )
		g_Arg.push_back( b );
	if ( g_Cmd.count( a ) )
		g_Cmd[a]();
	else
		g_Out += "no such command\n";
}

static void Level( const char *map )
{
	g_F.pfnServerDeactivate();
	g_bActive = false;
	g_Asset.clear();
	for ( int i = 0; i < EDICTS; i++ )
	{
		Clear( i );
		g_Ed[i].free = i >= 1 && i < 33;
	}
	g_nEd = 33;
	g_Asset.insert( "models/error.mdl" );
	g_Ed[0].v.classname = Alloc( "worldspawn" );
	Link( &g_Ed[0], "worldspawn" );
	g_Gl.time = 1;
	g_Gl.mapname = Alloc( map );
	// what every test map has: a "thing", a trigger_script "lever" and a monster "beast"
	edict_t *r = Create();
	Link( r, "info_target" );
	r->v.targetname = Alloc( "thing" );
	r->v.origin = Vector( 10, 20, 30 );
	edict_t *s = Create();
	Link( s, "trigger_script" );
	s->v.targetname = Alloc( "lever" );
	s->v.message = Alloc( "Lever" );
	edict_t *b = Create();
	Link( b, "monster_generic" );
	b->v.targetname = Alloc( "beast" );
	b->v.origin = Vector( 5000, 0, 0 );
	b->v.flags = FL_MONSTER;
	b->v.takedamage = DAMAGE_AIM;
	b->v.health = 5;
	g_F.pfnServerActivate( g_Ed, g_nEd, g_Gl.maxClients );
	g_bActive = true;
}

// a level whose worldspawn runs CWorld::Spawn too (Level only creates it): the rules and the skill values (B601)
static void WorldLevel( void )
{
	Level( "ok_store" );
	g_bActive = false;
	g_F.pfnSpawn( &g_Ed[0] );
	g_bActive = true;
}

static void Player( void )
{
	g_Ed[1].free = FALSE;
	Link( &g_Ed[1], "player" );
	g_Ed[1].v.netname = Alloc( "Simon" );
	g_Ed[1].v.flags = FL_CLIENT;
	g_Ed[1].v.health = g_Ed[1].v.max_health = 100;
	g_Ed[1].v.deadflag = DEAD_NO;
}

static void Frames( int n )
{
	for ( int i = 0; i < n; i++ )
	{
		g_Gl.time += 0.1f;
		g_Gl.frametime = 0.1f;
		g_F.pfnStartFrame();
		for ( int k = 33; k < g_nEd; k++ )	// what the engine frees after a frame
		{
			if ( !g_Ed[k].free && ( g_Ed[k].v.flags & FL_KILLME ) )
				Remove( &g_Ed[k] );
		}
	}
}

static void Expect( const char *what, const std::string &text, bool want )
{
	bool has = g_Out.find( text ) != std::string::npos;
	if ( has == want )
		g_nOk++;
	else
	{
		g_nBad++;
		printf( "FAILED %s: %s \"%s\"\n--- console\n%s---\n", what, want ? "no" : "there is", text.c_str(), g_Out.c_str() );
	}
}

// where it crashed, as an address in hl.dll's link map (build/link/hl/hl.dll.map)
static LONG WINAPI Crash( EXCEPTION_POINTERS *e )
{
	printf( "CRASH %08lX at hl.dll+0x%X, address %08lX\n", e->ExceptionRecord->ExceptionCode,
		(unsigned)( (char *)e->ExceptionRecord->ExceptionAddress - (char *)g_hDll ), (unsigned long)e->ExceptionRecord->ExceptionInformation[1] );
	DWORD *sp = (DWORD *)e->ContextRecord->Esp;
	for ( int i = 0, n = 0; i < 400 && n < 24; i++ )
	{
		DWORD v = sp[i] - (DWORD)g_hDll;
		if ( v > 0x1000 && v < 0x300000 )
		{
			printf( " +0x%X", (unsigned)v );
			n++;
		}
	}
	printf( "\n" );
	return EXCEPTION_EXECUTE_HANDLER;
}

int main( int argc, char **argv )
{
	SetUnhandledExceptionFilter( Crash );
	setvbuf( stdout, NULL, _IONBF, 0 );
	g_hDll = LoadLibraryA( argv[1] );
	if ( !g_hDll )
	{
		printf( "cannot load %s (%lu)\n", argv[1], GetLastError() );
		return 2;
	}
	g_Gl.pStringBase = "";
	g_Gl.maxClients = 1;
	g_Gl.maxEntities = EDICTS;
	enginefuncs_t eng;
	Table( &eng );
	typedef void( WINAPI * Give_t )( enginefuncs_t *, globalvars_t * );
	typedef int ( *Api_t )( DLL_FUNCTIONS *, int );
	Give_t give = (Give_t)GetProcAddress( g_hDll, "GiveFnptrsToDll" );
	Api_t api = (Api_t)GetProcAddress( g_hDll, "GetEntityAPI" );
	if ( !give || !api )
	{
		puts( "not a game DLL" );
		return 2;
	}
	give( &eng, &g_Gl );
	if ( !api( &g_F, INTERFACE_VERSION ) )
	{
		puts( "GetEntityAPI refused" );
		return 2;
	}
	g_F.pfnGameInit();
	SetS( "rc_campaign", "test" );
	SetS( "difficulty", "3" );

	if ( argc > 2 && !strcmp( argv[2], "api" ) )
	{
		Cmd( "rc_script_api" );
		printf( "%s", g_Out.c_str() );
		return g_Out.find( "written" ) == std::string::npos;
	}

	// every script of scripts/maps by itself
	std::vector<std::string> maps;
	WIN32_FIND_DATAA fd;
	HANDLE h = FindFirstFileA( "cryoffear\\custom\\test\\scripts\\maps\\*.as", &fd );
	if ( h != INVALID_HANDLE_VALUE )
	{
		do
			maps.push_back( std::string( fd.cFileName, strlen( fd.cFileName ) - 3 ) );
		while ( FindNextFileA( h, &fd ) );
	}
	for ( size_t i = 0; i < maps.size(); i++ )
	{
		if ( argc > 2 && maps[i] != argv[2] )
			continue;
		printf( "%s\n", maps[i].c_str() );
		g_Out.clear();
		DWORD t = GetTickCount();
		g_F.pfnResetGlobalState();
		Level( maps[i].c_str() );
		Player();
		Frames( 3 );
		edict_t *l = FindStr( NULL, "targetname", "lever" );
		for ( int k = 0; k < 3; k++ )
		{
			g_F.pfnUse( l, &g_Ed[1] );
			Frames( 10 );
		}
		// B606: "// client: <command> <args>" lines are console commands the player's game sends (rc_page)
		FILE *cf = fopen( ( "cryoffear/custom/test/scripts/maps/" + maps[i] + ".as" ).c_str(), "r" );
		char cline[512];
		while ( cf && fgets( cline, sizeof( cline ), cf ) )
		{
			cline[strcspn( cline, "\r\n" )] = 0;
			if ( strncmp( cline, "// client: ", 11 ) )
				continue;
			g_Arg.clear();
			for ( char *tok = strtok( cline + 11, " " ); tok; tok = strtok( NULL, " " ) )
				g_Arg.push_back( tok );
			g_F.pfnClientCommand( &g_Ed[1] );
			Frames( 2 );
		}
		if ( cf )
			fclose( cf );
		DWORD u = GetTickCount();
		g_F.pfnServerDeactivate();
		if ( GetTickCount() - u > 300 )
			printf( "  %lu ms to play, %lu ms to end\n", u - t, GetTickCount() - u );
		t = GetTickCount() - t;
		if ( t > 8000 )
		{
			g_nBad++;
			printf( "FAILED %s: took %lu ms\n", maps[i].c_str(), t );
		}
		FILE *f = fopen( ( "cryoffear/custom/test/scripts/maps/" + maps[i] + ".as" ).c_str(), "r" );
		char line[512];
		while ( f && fgets( line, sizeof( line ), f ) )
		{
			line[strcspn( line, "\r\n" )] = 0;
			if ( !strncmp( line, "// expect: ", 11 ) )
				Expect( maps[i].c_str(), line + 11, true );
			if ( !strncmp( line, "// never: ", 10 ) )
				Expect( maps[i].c_str(), line + 10, false );
		}
		if ( f )
			fclose( f );
	}
	if ( argc > 2 )
		return g_nBad != 0;

	// the Store: through a level change, a save and a load, and emptied by a new game
	puts( "the Store" );
	g_F.pfnResetGlobalState();
	Level( "ok_store" );
	Player();
	Frames( 2 );
	static char buf[65536];
	static char *tokens[4096];
	SAVERESTOREDATA *sd = (SAVERESTOREDATA *)calloc( 1, sizeof( SAVERESTOREDATA ) );
	sd->pBaseData = sd->pCurrentData = buf;
	sd->bufferSize = sizeof( buf );
	sd->pTokens = tokens;
	sd->tokenCount = 4096;
	g_F.pfnSaveGlobalState( sd );
	int size = sd->size;
	g_Out.clear();
	Level( "ok_store" );
	Expect( "Store, next level", "seen 1 text kept", true );
	g_F.pfnResetGlobalState();
	g_Out.clear();
	Level( "ok_store" );
	Expect( "Store, new game", "seen 0 text none", true );
	sd->pCurrentData = buf;
	sd->size = 0;
	sd->bufferSize = size;
	g_F.pfnRestoreGlobalState( sd );
	g_Out.clear();
	g_F.pfnRestore( &g_Ed[0], NULL, 0 );
	Level( "ok_store" );
	Expect( "Store, load", "seen 1 text kept", true );
	// a save from before there was a Store
	g_F.pfnResetGlobalState();
	memset( buf, 0, sizeof( buf ) );
	sd->pCurrentData = buf;
	sd->size = 0;
	sd->bufferSize = sizeof( buf );
	g_F.pfnSaveGlobalState( sd );
	sd->bufferSize = sd->size;
	sd->pCurrentData = buf;
	sd->size = 0;
	g_F.pfnRestoreGlobalState( sd );
	g_Out.clear();
	Level( "ok_store" );
	Expect( "Store, old save", "seen 0 text none", true );

	// a story map, a map outside the campaign's folder, no campaign: no scripts
	puts( "where scripts run" );
	g_Out.clear();
	Level( "c_start" );
	Frames( 2 );
	Expect( "a map that is not the campaign's", "ReCoF scripts", false );
	SetS( "rc_campaign", "" );
	Level( "ok_store" );
	Expect( "no campaign", "ReCoF scripts", false );
	SetS( "rc_campaign", "../test" );
	Level( "ok_store" );
	Expect( "a folder outside custom", "ReCoF scripts", false );
	SetS( "rc_campaign", "test" );

	puts( "rc_script_check" );
	g_Out.clear();
	Cmd( "rc_script_check", "test" );
	Expect( "rc_script_check", "ok      main.as", true );
	Expect( "rc_script_check", "ERRORS  maps/bad_syntax.as", true );
	// B602: rc_campaign_check
	puts( "rc_campaign_check" );
	g_Out.clear();
	Cmd( "rc_campaign_check", "test" );
	Expect( "rc_campaign_check", "Manifest: maps/test.custom, \"Test\" by me, first map check1", true );
	Expect( "rc_campaign_check", "first map check1: MISSING", false );
	Expect( "rc_campaign_check", "sound/ambience/missing.wav  (check1)", true );
	Expect( "rc_campaign_check", "sprites/missing.spr  (check1)", true );
	Expect( "rc_campaign_check", "maps/c_nowhere.bsp  (check1)", true );
	Expect( "rc_campaign_check", "nothere.wad  (check1)", true );
	Expect( "rc_campaign_check", "gfx/env/noskyrt.tga  (check1)", true );
	Expect( "rc_campaign_check", "models/test.mdl  (check1)", false );
	Expect( "rc_campaign_check", "Replaces: 1 of the game's files", true );
	Expect( "rc_campaign_check", "  models/test.mdl", true );
	Expect( "rc_campaign_check", "sound/doors/test.wav  (custom/other)", true );
	Expect( "rc_campaign_check", "rc_script_check test compiles them", true );
	g_Out.clear();
	Cmd( "rc_campaign_check", "../test" );
	Expect( "rc_campaign_check outside custom", "usage: rc_campaign_check", true );

	// B601: a campaign's own skill.cfg sets skill values, and nothing else, until another campaign or the main game
	puts( "a campaign's skill.cfg" );
	FILE *sk = fopen( "cryoffear/custom/test/skill.cfg", "w" );
	fputs( "// a test\nsk_syringe_heal1 \"77\"\n  sk_syringe_heal2 12 // a comment\nexec evil.cfg\nsv_cheats 1\nsk_syringe_heal3\n", sk );
	fclose( sk );
	SetS( "sk_syringe_heal1", "5" );
	SetS( "sk_syringe_heal2", "6" );
	SetS( "sk_syringe_heal3", "7" );
	SetS( "sv_cheats", "0" );
	SetS( "rc_campaign", "" );
	WorldLevel();
	SetS( "rc_campaign", "test" );
	WorldLevel();
	Check( "skill.cfg: its values", GetF( "sk_syringe_heal1" ) == 77 && GetF( "sk_syringe_heal2" ) == 12 && GetF( "sk_syringe_heal3" ) == 7 );
	Check( "skill.cfg: no other variable", GetF( "sv_cheats" ) == 0 );
	WorldLevel();
	Check( "skill.cfg: kept over a level change", GetF( "sk_syringe_heal1" ) == 77 );
	SetS( "rc_campaign", "" );
	WorldLevel();
	Check( "skill.cfg: the game's values in the main game", GetF( "sk_syringe_heal1" ) == 5 && GetF( "sk_syringe_heal2" ) == 6 );
	remove( "cryoffear/custom/test/skill.cfg" );
	SetS( "rc_campaign", "test" );
	printf( "%d checks ok, %d failed\n", g_nOk, g_nBad );
	return g_nBad != 0;
}
