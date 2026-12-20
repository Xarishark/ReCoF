// ReCoF campaign scripts (B593, docs/scripting.md): AngelScript in the game DLL, for custom campaigns in
// cryoffear/custom/<folder>/ only. rc_script.cpp loads and runs them, rc_script_api.cpp is what they can call,
// rc_script_string.cpp their string type. This header is for the three of them and for the game's hook points.
#ifndef RC_SCRIPT_H
#define RC_SCRIPT_H

class CBaseEntity;
class CBasePlayer;
class CSave;
class CRestore;

//-----------------------------------------------------------------------------
// The game's hook points. Each does nothing when the running map has no scripts
//-----------------------------------------------------------------------------
void RcScript_Init( void );			// GameDLLInit: the console commands
void RcScript_WorldRestored( void );	// DispatchRestore of the world: this level comes from a save, or was visited before
void RcScript_LevelStart( edict_t *pEdicts, int nEdicts );	// the end of ServerActivate, while assets can still be precached
void RcScript_LevelEnd( void );		// ServerDeactivate
void RcScript_Frame( void );		// StartFrame
void RcScript_MonsterKilled( CBaseEntity *pMonster, entvars_t *pevAttacker );	// CBaseMonster::TakeDamage
void RcScript_PageEvent( CBasePlayer *pPlayer, const char *pszName, const char *pszValue );	// B606: rc_page from a player's page
void RcScript_PlayerUse( CBasePlayer *pPlayer, CBaseEntity *pUsed );	// CBasePlayer::PlayerUse
void RcScript_LevelChange( const char *pszMap );	// h_export.cpp, before the engine's changelevel
void RcScript_NoteClass( const char *pszClass );	// UTIL_PrecacheOther and the weapons': this class can be created later
bool RcScript_Call( const char *pszFunction, CBaseEntity *pActivator, CBaseEntity *pCaller );	// trigger_script

// the Store, kept across levels and in saves (world.cpp, beside the global states)
void RcScript_StoreReset( void );
void RcScript_StoreSave( CSave &save );
void RcScript_StoreRestore( CRestore &restore, SAVERESTOREDATA *pSaveData );

// h_export.cpp: an asset asked for too late (the engine ends the game for it) while scripts run is replaced
bool RcScript_LateAsset( const char *pszName, bool bSound );
void RcScript_NoteAsset( const char *pszName, bool bSound );

#ifdef RC_SCRIPT_INTERNAL

#include <string>
#include <map>
#include <set>
#include <vector>
#include "../external/angelscript/include/angelscript.h"

#define RC_SCRIPT_API		2		// #recof_api: grows, and nothing in it is ever removed or changed (2: pages, B606)
#define RC_STRING_MAX		16384	// characters in a script's string

// the memory scripts use, counted (rc_script.cpp): past the soft limit a script is stopped at its next statement
void *RcScriptAlloc( size_t n );
void RcScriptFree( void *p );

template <class T> struct RcCounted
{
	typedef T value_type;
	RcCounted() {}
	template <class U> RcCounted( const RcCounted<U> & ) {}
	T *allocate( size_t n )
	{
		void *p = RcScriptAlloc( n * sizeof( T ) );
		if ( !p )
			throw std::bad_alloc();
		return (T *)p;
	}
	void deallocate( T *p, size_t ) { RcScriptFree( p ); }
	template <class U> struct rebind { typedef RcCounted<U> other; };
};
template <class T, class U> inline bool operator==( const RcCounted<T> &, const RcCounted<U> & ) { return true; }
template <class T, class U> inline bool operator!=( const RcCounted<T> &, const RcCounted<U> & ) { return false; }
typedef std::basic_string<char, std::char_traits<char>, RcCounted<char> > RcString;

// an entity as scripts hold it: never the game's pointer, so one that is gone is only an entity that does nothing.
// There is one of these for each entity, so "is" works
struct RcEnt
{
	int			refs;
	int			index, serial;	// index -1: from a level that is over
	char		szClass[64], szName[64];	// as last seen, for one that is gone
	Vector		vecLast;

	void AddRef( void ) { refs++; }
	void Release( void ) { if ( --refs == 0 ) delete this; }
	CBaseEntity *Get( void ) const;
	CBasePlayer *Player( void ) const;
};
RcEnt *RcScriptWrap( CBaseEntity *pEntity );	// no reference added (the API's handles are auto handles)

// what is registered, for the reference and the editor's completion file
struct RcDoc
{
	std::string group, type, ns, decl, doc;
};
extern std::vector<RcDoc> g_RcDocs;

void RcScriptRegisterString( asIScriptEngine *pEngine );
void RcScriptRegisterApi( asIScriptEngine *pEngine );
void RcDocAdd( const char *group, const char *type, const char *ns, const char *decl, const char *doc );
void RcCheck( int r, const char *pszWhat );		// a registration that fails is a mistake in ReCoF: said in the console

void RcThrow( const char *fmt, ... );	// the running script's error
void RcSay( const char *fmt, ... );		// a line in the console
bool RcLoading( void );					// OnPrecache and OnMapStart run: assets can be precached
bool RcAssetKnown( const char *pszName, bool bSound );
bool RcClassKnown( const char *pszClass );
bool RcSpend( size_t n );				// string memory that stays until the map ends
bool RcMessageAllowed( void );			// network messages in this frame
string_t RcKeep( const char *psz );		// the text in the map's memory, each text once
int RcTimerAdd( asIScriptFunction *pFunc, float flSeconds, bool bRepeat );
void RcTimerStop( int id );
const char *RcCampaignFolder( void );

extern std::map<std::string, std::string> g_RcStore;

#endif // RC_SCRIPT_INTERNAL

#endif // RC_SCRIPT_H
