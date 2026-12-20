// ReCoF campaign scripts (B593): everything a script can call, each with the line the reference shows (rc_script_api,
// docs/script-api.md). Script API 1: add to it, never take away or change the meaning of what is here; a campaign made
// for it has to work for good.
//
// Rules for a function here: it takes what the script gives and can be given nonsense (an entity that is gone, a wrong
// name, a number that is not one), so it checks everything the engine or the game would stop on.
#include <string>
#include <map>
#include <set>
#include <vector>
#include <new>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "gamerules.h"
#include "shake.h"
#define RC_SCRIPT_INTERNAL
#include "rc_script.h"
#include "../external/angelscript/add_on/scriptarray/scriptarray.h"

extern void UTIL_ProMessage( CBaseEntity *pEntity, const char *pMessage, int colour, bool all );
extern bool UTIL_RcEntvar( entvars_t *pev, const char *pszName, char *pszOut, int len );	// util.cpp
extern void UTIL_PrecacheOtherWeapon( const char *szClassname );	// weapons.cpp
extern bool showobjective;	// player.cpp

static bool Finite( float f ) { return f > -1e8f && f < 1e8f; }	// false for NaN too
static float Clamp( float f, float lo, float hi ) { return !( f >= lo ) ? lo : f > hi ? hi : f; }

static bool PosOk( const Vector &v )
{
	if ( Finite( v.x ) && Finite( v.y ) && Finite( v.z ) && fabs( v.x ) <= 16384 && fabs( v.y ) <= 16384 && fabs( v.z ) <= 16384 )
		return true;
	RcThrow( "a position outside the world" );
	return false;
}

static bool VecOk( const Vector &v )
{
	if ( Finite( v.x ) && Finite( v.y ) && Finite( v.z ) )
		return true;
	RcThrow( "a vector that is not a number" );
	return false;
}

// a game file: no drive, no parent folder, no leading slash
static bool FileOk( const RcString &s )
{
	if ( s.empty() || s.length() > 100 || s[0] == '/' || s.find( ".." ) != RcString::npos || s.find( ':' ) != RcString::npos || s.find( '\\' ) != RcString::npos )
		return false;
	for ( size_t i = 0; i < s.length(); i++ )
	{
		if ( (unsigned char)s[i] < ' ' )
			return false;
	}
	return true;
}

static bool Ends( const RcString &s, const char *psz )
{
	size_t n = strlen( psz );
	return s.length() >= n && !stricmp( s.c_str() + s.length() - n, psz );
}

static bool Starts( const RcString &s, const char *psz ) { return !strnicmp( s.c_str(), psz, strlen( psz ) ); }
static bool GameFile( const RcString &s )	// the running campaign's folder is searched too
{
	byte *p = LOAD_FILE_FOR_ME( (char *)s.c_str(), NULL );
	if ( p )
		FREE_FILE( p );
	return p != NULL;
}

//-----------------------------------------------------------------------------
// Vector
//-----------------------------------------------------------------------------
static void VecNew( Vector *p ) { p->x = p->y = p->z = 0; }
static void VecNew3( float x, float y, float z, Vector *p ) { p->x = x; p->y = y; p->z = z; }
static void VecCopy( const Vector &o, Vector *p ) { p->x = o.x; p->y = o.y; p->z = o.z; }
static Vector &VecAssign( const Vector &o, Vector &v ) { v.x = o.x; v.y = o.y; v.z = o.z; return v; }
static Vector VecAdd( const Vector &a, const Vector &b ) { return Vector( a.x + b.x, a.y + b.y, a.z + b.z ); }
static Vector VecSub( const Vector &a, const Vector &b ) { return Vector( a.x - b.x, a.y - b.y, a.z - b.z ); }
static Vector VecMul( const Vector &a, float f ) { return Vector( a.x * f, a.y * f, a.z * f ); }
static Vector VecDiv( const Vector &a, float f )
{
	if ( f == 0 )
	{
		RcThrow( "a vector divided by 0" );
		return a;
	}
	return Vector( a.x / f, a.y / f, a.z / f );
}
static Vector VecNeg( const Vector &a ) { return Vector( -a.x, -a.y, -a.z ); }
static Vector &VecAddTo( const Vector &o, Vector &v ) { v.x += o.x; v.y += o.y; v.z += o.z; return v; }
static Vector &VecSubTo( const Vector &o, Vector &v ) { v.x -= o.x; v.y -= o.y; v.z -= o.z; return v; }
static bool VecEq( const Vector &a, const Vector &b ) { return a.x == b.x && a.y == b.y && a.z == b.z; }
static float VecLen( const Vector &v ) { return sqrt( v.x * v.x + v.y * v.y + v.z * v.z ); }
static float VecDot( const Vector &a, const Vector &b ) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static Vector VecNorm( const Vector &v )
{
	float n = VecLen( v );
	return n > 0 ? Vector( v.x / n, v.y / n, v.z / n ) : Vector( 0, 0, 0 );
}
static RcString VecText( const Vector &v )
{
	char sz[120];
	_snprintf( sz, sizeof( sz ) - 1, "%g %g %g", v.x, v.y, v.z );
	sz[sizeof( sz ) - 1] = 0;
	return RcString( sz );
}

//-----------------------------------------------------------------------------
// Entity
//-----------------------------------------------------------------------------
static bool EntValid( RcEnt *e ) { return e->Get() != NULL; }
static bool EntAlive( RcEnt *e )
{
	CBaseEntity *p = e->Get();
	return p && p->IsAlive() && p->pev->deadflag == DEAD_NO;
}
static bool EntIsPlayer( RcEnt *e ) { return e->Player() != NULL; }
static bool EntIsMonster( RcEnt *e )
{
	CBaseEntity *p = e->Get();
	return p && ( p->pev->flags & FL_MONSTER );
}
static RcString EntClass( RcEnt *e )
{
	CBaseEntity *p = e->Get();
	return RcString( p ? STRING( p->pev->classname ) : e->szClass );
}
static RcString EntName( RcEnt *e )
{
	CBaseEntity *p = e->Get();
	if ( !p )
		return RcString( e->szName );
	string_t i = p->IsPlayer() ? p->pev->netname : p->pev->targetname;
	return RcString( STRING( i ) );
}
static void EntSetName( const RcString &s, RcEnt *e )
{
	CBaseEntity *p = e->Get();
	if ( !p || p->IsPlayer() )
		return;
	if ( s.length() > 63 )
	{
		RcThrow( "a name longer than 63 characters" );
		return;
	}
	p->pev->targetname = s.empty() ? 0 : RcKeep( s.c_str() );
}
static Vector EntOrigin( RcEnt *e )
{
	CBaseEntity *p = e->Get();
	return p ? p->pev->origin : e->vecLast;
}
static void EntSetOrigin( const Vector &v, RcEnt *e )
{
	CBaseEntity *p = e->Get();
	if ( !p || p->edict() == INDEXENT( 0 ) || !PosOk( v ) )
		return;
	UTIL_SetOrigin( p, v );
	if ( p->IsPlayer() )
		( (CBasePlayer *)p )->m_vPreviousOrigin = v;
}
static Vector EntCenter( RcEnt *e )
{
	CBaseEntity *p = e->Get();
	return p ? p->Center() : e->vecLast;
}
static Vector EntAngles( RcEnt *e )
{
	CBaseEntity *p = e->Get();
	return p ? ( p->IsPlayer() ? p->pev->v_angle : p->pev->angles ) : Vector( 0, 0, 0 );
}
static void EntSetAngles( const Vector &v, RcEnt *e )
{
	CBaseEntity *p = e->Get();
	if ( !p || p->edict() == INDEXENT( 0 ) || !VecOk( v ) )
		return;
	p->pev->angles = v;
	if ( p->IsPlayer() )
	{
		p->pev->v_angle = v;
		p->pev->fixangle = TRUE;
	}
}
static Vector EntVelocity( RcEnt *e )
{
	CBaseEntity *p = e->Get();
	return p ? p->pev->velocity : Vector( 0, 0, 0 );
}
static void EntSetVelocity( const Vector &v, RcEnt *e )
{
	CBaseEntity *p = e->Get();
	if ( p && p->edict() != INDEXENT( 0 ) && VecOk( v ) )
		p->pev->velocity = v;
}
static float EntHealth( RcEnt *e )
{
	CBaseEntity *p = e->Get();
	return p ? p->pev->health : 0;
}
static void EntSetHealth( float f, RcEnt *e )
{
	CBaseEntity *p = e->Get();
	if ( !p || !Finite( f ) )
		return;
	// not a way to kill: Damage does that, with everything that goes with it
	p->pev->health = p->IsPlayer() ? Clamp( f, 1, p->pev->max_health > 1 ? p->pev->max_health : 100 ) : Clamp( f, 1, 1000000 );
}
static float EntMaxHealth( RcEnt *e )
{
	CBaseEntity *p = e->Get();
	return p ? p->pev->max_health : 0;
}
static bool EntVisible( RcEnt *e )
{
	CBaseEntity *p = e->Get();
	return p && !( p->pev->effects & EF_NODRAW );
}
static void EntSetVisible( bool b, RcEnt *e )
{
	CBaseEntity *p = e->Get();
	if ( !p || p->edict() == INDEXENT( 0 ) )
		return;
	if ( b )
		p->pev->effects &= ~EF_NODRAW;
	else
		p->pev->effects |= EF_NODRAW;
}

static void EntUse( RcEnt *e, RcEnt *by )
{
	CBaseEntity *p = e->Get(), *q = by ? by->Get() : NULL;
	if ( p && !p->IsPlayer() && p->edict() != INDEXENT( 0 ) )
		p->Use( q ? q : CBaseEntity::Instance( INDEXENT( 0 ) ), q ? q : CBaseEntity::Instance( INDEXENT( 0 ) ), USE_TOGGLE, 0 );
}

static void EntRemove( RcEnt *e )
{
	CBaseEntity *p = e->Get();
	if ( !p )
		return;
	if ( p->IsPlayer() || p->edict() == INDEXENT( 0 ) || ( dynamic_cast<CBasePlayerItem *>( p ) && p->pev->owner ) )
	{
		RcThrow( "%s cannot be removed", STRING( p->pev->classname ) );
		return;
	}
	RcScriptWrap( p );	// its name and place, to be read after it is gone
	UTIL_Remove( p );
}

static void EntDamage( RcEnt *e, float f, RcEnt *by )
{
	CBaseEntity *p = e->Get(), *q = by ? by->Get() : NULL;
	if ( !p || !Finite( f ) || f <= 0 || p->edict() == INDEXENT( 0 ) )
		return;
	entvars_t *pevBy = q ? q->pev : VARS( INDEXENT( 0 ) );
	p->TakeDamage( pevBy, pevBy, f, DMG_GENERIC );
}

static float EntDistance( RcEnt *e, RcEnt *o )
{
	if ( !o )
	{
		RcThrow( "Distance to null" );
		return 0;
	}
	return VecLen( VecSub( EntOrigin( e ), EntOrigin( o ) ) );
}

static bool EntCanSee( RcEnt *e, RcEnt *o )
{
	CBaseEntity *p = e->Get(), *q = o ? o->Get() : NULL;
	return p && q && p->FVisible( q );
}

static void EntPlaySound( RcEnt *e, const RcString &s, float flVolume, float flAttenuation, int iPitch )
{
	CBaseEntity *p = e->Get();
	if ( !p || !RcMessageAllowed() )
		return;
	if ( !RcAssetKnown( s.c_str(), true ) )
	{
		RcThrow( "the sound %s was not loaded with the map: PrecacheSound it in OnPrecache", s.c_str() );
		return;
	}
	EMIT_SOUND_DYN( p->edict(), CHAN_AUTO, STRING( RcKeep( s.c_str() ) ), Clamp( flVolume, 0, 1 ), Clamp( flAttenuation, 0, 4 ), 0, (int)Clamp( (float)iPitch, 1, 255 ) );
}

static void EntSetModel( RcEnt *e, const RcString &s )
{
	CBaseEntity *p = e->Get();
	if ( !p || p->IsPlayer() || p->edict() == INDEXENT( 0 ) )
		return;
	if ( !RcAssetKnown( s.c_str(), false ) )
	{
		RcThrow( "the model %s was not loaded with the map: PrecacheModel it in OnPrecache", s.c_str() );
		return;
	}
	SET_MODEL( p->edict(), STRING( RcKeep( s.c_str() ) ) );
}

// keys that would give the engine a number or a class it does not check
static bool KeyOk( const RcString &k )
{
	static const char *s_pszNo[] = { "classname", "modelindex", "weaponmodel", "viewmodel", "globalname", "netname", "flags", "movetype", "solid", "waterlevel" };
	for ( int i = 0; i < (int)ARRAYSIZE( s_pszNo ); i++ )
	{
		if ( !stricmp( k.c_str(), s_pszNo[i] ) )
			return false;
	}
	return !k.empty() && k.length() < 64;
}

static RcEnt *EntSetKey( RcEnt *e, const RcString &k, const RcString &v )
{
	CBaseEntity *p = e->Get();
	if ( !p || p->IsPlayer() || p->edict() == INDEXENT( 0 ) )
		return e;
	if ( !KeyOk( k ) || v.length() > 255 )
	{
		RcThrow( "the key \"%s\" cannot be set by a script", k.c_str() );
		return e;
	}
	if ( !RcSpend( k.length() + v.length() + 2 ) )	// most entities copy it into the map's memory
		return e;
	char szKey[64], szValue[256], szClass[64];
	strcpy( szKey, k.c_str() );
	strcpy( szValue, v.c_str() );
	strncpy( szClass, STRING( p->pev->classname ), 63 );
	szClass[63] = 0;
	KeyValueData kv;
	kv.szClassName = szClass;
	kv.szKeyName = szKey;
	kv.szValue = szValue;
	kv.fHandled = FALSE;
	DispatchKeyValue( p->edict(), &kv );
	return e;
}

static RcString EntGetKey( RcEnt *e, const RcString &k )
{
	CBaseEntity *p = e->Get();
	char sz[256] = "";
	if ( p )
		UTIL_RcEntvar( p->pev, k.c_str(), sz, sizeof( sz ) );
	return RcString( sz );
}

static RcEnt *EntSpawn( RcEnt *e )
{
	CBaseEntity *p = e->Get();
	if ( !p || p->IsPlayer() || p->edict() == INDEXENT( 0 ) )
		return e;
	if ( p->pev->iuser4 != 0x5243 )
	{
		RcThrow( "Spawn is for an entity CreateEntity made, once" );
		return e;
	}
	p->pev->iuser4 = 0;
	edict_t *pEdict = p->edict();
	if ( DispatchSpawn( pEdict ) == -1 )
		REMOVE_ENTITY( pEdict );
	return e;
}

static RcEnt *PlayerToEnt( RcEnt *e ) { return e; }
static RcEnt *EntToPlayer( RcEnt *e ) { return e->Player() ? e : NULL; }

//-----------------------------------------------------------------------------
// Player
//-----------------------------------------------------------------------------
static int PlayerNumber( RcEnt *e ) { return e->Player() ? ENTINDEX( e->Get()->edict() ) : 0; }

static bool PlayerGive( RcEnt *e, const RcString &s )
{
	CBasePlayer *p = e->Player();
	if ( !p || !p->IsAlive() )
		return false;
	if ( Starts( s, "weapon_" ) || Starts( s, "ammo_" ) || Starts( s, "item_" ) )
	{
		if ( !RcClassKnown( s.c_str() ) )
		{
			RcThrow( "%s was not loaded with the map: PrecacheEntity it in OnPrecache, or check its name", s.c_str() );
			return false;
		}
		p->GiveNamedItem( STRING( RcKeep( s.c_str() ) ), false, false );
		return true;
	}
	if ( !FileOk( s ) || !Starts( s, "inventoryitems/" ) || !Ends( s, ".txt" ) || !GameFile( s ) )
	{
		RcThrow( "%s is not a weapon_, ammo_ or item_ name, nor a file of inventoryitems/", s.c_str() );
		return false;
	}
	string_t i = RcKeep( s.c_str() );
	return i && p->AddItemToInventory( i, 0, 0 );
}

static bool PlayerHas( RcEnt *e, const RcString &s )
{
	CBasePlayer *p = e->Player();
	if ( !p || s.length() > 120 )
		return false;
	char sz[128];
	strcpy( sz, s.c_str() );
	return Starts( s, "weapon_" ) ? p->HasNamedPlayerItem( sz ) != 0 : p->HasItemInSlot( sz, false ) != 0;
}

static bool PlayerTake( RcEnt *e, const RcString &s )
{
	CBasePlayer *p = e->Player();
	if ( !p || s.length() > 120 )
		return false;
	if ( Starts( s, "weapon_" ) )
	{
		RcThrow( "Take is for things of inventoryitems/, not for weapons" );
		return false;
	}
	char sz[128];
	strcpy( sz, s.c_str() );
	return p->HasItemInSlot( sz, true ) != 0;
}

static void Text( CBasePlayer *p, const RcString &s, float flSeconds, float y, const Vector &color, float x )
{
	if ( !RcMessageAllowed() )
		return;
	hudtextparms_t tp;
	memset( &tp, 0, sizeof( tp ) );
	tp.x = x < 0 ? -1 : Clamp( x, 0, 1 );
	tp.y = y < 0 ? -1 : Clamp( y, 0, 1 );
	tp.r1 = tp.r2 = (byte)Clamp( color.x, 0, 255 );
	tp.g1 = tp.g2 = (byte)Clamp( color.y, 0, 255 );
	tp.b1 = tp.b2 = (byte)Clamp( color.z, 0, 255 );
	tp.a1 = 255;
	tp.fadeinTime = 0.2f;
	tp.fadeoutTime = 0.5f;
	tp.holdTime = Clamp( flSeconds, 0.1f, 60 );
	tp.channel = 3;
	char sz[400];
	strncpy( sz, s.c_str(), sizeof( sz ) - 1 );
	sz[sizeof( sz ) - 1] = 0;
	if ( p )
		UTIL_HudMessage( p, tp, sz );
	else
		UTIL_HudMessageAll( tp, sz );
}

static void PlayerText( RcEnt *e, const RcString &s, float flSeconds, float y, const Vector &color, float x )
{
	if ( e->Player() )
		Text( e->Player(), s, flSeconds, y, color, x );
}
static void TextAll( const RcString &s, float flSeconds, float y, const Vector &color, float x ) { Text( NULL, s, flSeconds, y, color, x ); }

static void Message( CBasePlayer *p, const RcString &s )
{
	if ( !RcMessageAllowed() )
		return;
	char sz[180];	// a user message holds 192 bytes
	strncpy( sz, s.c_str(), sizeof( sz ) - 1 );
	sz[sizeof( sz ) - 1] = 0;
	UTIL_ProMessage( p, sz, 4, p == NULL );
}
static void PlayerMessage( RcEnt *e, const RcString &s )
{
	if ( e->Player() )
		Message( e->Player(), s );
}
static void MessageAll( const RcString &s ) { Message( NULL, s ); }

static void PlayerHint( RcEnt *e, const RcString &s )
{
	CBasePlayer *p = e->Player();
	if ( p && s.length() < 64 && RcMessageAllowed() )
		p->ShowHint( RcKeep( s.c_str() ), false );
}

static void PlayerObjective( RcEnt *e, const RcString &s )
{
	CBasePlayer *p = e->Player();
	if ( !p || s.length() >= 64 )
		return;
	string_t i = RcKeep( s.c_str() );
	if ( !i )
		return;
	p->m_sObjectiveText = i;
	showobjective = true;
}

static void PlayerFadeOut( RcEnt *e, float flSeconds, const Vector &c )
{
	if ( e->Player() && RcMessageAllowed() )
		UTIL_ScreenFade( e->Player(), Vector( Clamp( c.x, 0, 255 ), Clamp( c.y, 0, 255 ), Clamp( c.z, 0, 255 ) ), Clamp( flSeconds, 0, 60 ), 0, 255, FFADE_OUT | FFADE_STAYOUT );
}
static void PlayerFadeIn( RcEnt *e, float flSeconds, const Vector &c )
{
	if ( e->Player() && RcMessageAllowed() )
		UTIL_ScreenFade( e->Player(), Vector( Clamp( c.x, 0, 255 ), Clamp( c.y, 0, 255 ), Clamp( c.z, 0, 255 ) ), Clamp( flSeconds, 0, 60 ), 0, 255, FFADE_IN );
}

static void PlayerMusic( RcEnt *e, const RcString &s, bool bLoop, float flFade )
{
	CBasePlayer *p = e->Player();
	if ( !p )
		return;
	if ( !FileOk( s ) || !Ends( s, ".mp3" ) )
	{
		RcThrow( "%s is not an .mp3 file name", s.c_str() );
		return;
	}
	string_t i = RcKeep( s.c_str() );
	if ( i )
		p->PlayerSetMP3( i, bLoop ? 1 : 0, Clamp( flFade, 0, 60 ) );
}
static void PlayerStopMusic( RcEnt *e, float flFade )
{
	if ( e->Player() )
		e->Player()->PlayerStopMP3( Clamp( flFade, 0, 60 ) );
}

static void PlayerControl( RcEnt *e, bool b )
{
	if ( e->Player() && e->Player()->IsAlive() )
		e->Player()->EnableControl( b ? TRUE : FALSE );
}

//-----------------------------------------------------------------------------
// finding and making entities
//-----------------------------------------------------------------------------
static bool Findable( CBaseEntity *p ) { return p && p->pev && !( p->pev->flags & FL_KILLME ) && p->edict() != INDEXENT( 0 ); }

static RcEnt *FindByName( const RcString &s, RcEnt *after )
{
	CBaseEntity *p = after ? after->Get() : NULL;
	if ( s.empty() || ( after && !p ) )
		return NULL;
	do
		p = UTIL_FindEntityByTargetname( p, s.c_str() );
	while ( p && !Findable( p ) );
	return RcScriptWrap( p );
}

static RcEnt *FindByClass( const RcString &s, RcEnt *after )
{
	CBaseEntity *p = after ? after->Get() : NULL;
	if ( s.empty() || ( after && !p ) )
		return NULL;
	do
		p = UTIL_FindEntityByClassname( p, s.c_str() );
	while ( p && !Findable( p ) );
	return RcScriptWrap( p );
}

static RcEnt *FindInSphere( const Vector &v, float r, RcEnt *after )
{
	CBaseEntity *p = after ? after->Get() : NULL;
	if ( !PosOk( v ) || ( after && !p ) )
		return NULL;
	do
		p = UTIL_FindEntityInSphere( p, v, Clamp( r, 0, 8192 ) );
	while ( p && !Findable( p ) );
	return RcScriptWrap( p );
}

static RcEnt *CreateEnt( const RcString &s, const Vector &o, const Vector &a )
{
	if ( !PosOk( o ) || !VecOk( a ) )
		return NULL;
	if ( Starts( s, "player" ) || Starts( s, "worldspawn" ) || Starts( s, "bodyque" ) || Starts( s, "soundent" ) )
	{
		RcThrow( "a script cannot create %s", s.c_str() );
		return NULL;
	}
	if ( !RcClassKnown( s.c_str() ) )
	{
		RcThrow( "%s was not loaded with the map: PrecacheEntity it in OnPrecache, or check its name", s.c_str() );
		return NULL;
	}
	if ( NUMBER_OF_ENTITIES() > gpGlobals->maxEntities - 150 )	// the engine stops the game when there is none left
	{
		RcThrow( "too many entities on this map" );
		return NULL;
	}
	string_t i = RcKeep( s.c_str() );
	edict_t *p = i ? CREATE_NAMED_ENTITY( i ) : NULL;
	if ( FNullEnt( p ) )
		return NULL;
	p->v.origin = o;
	p->v.angles = a;
	p->v.iuser4 = 0x5243;	// until Spawn
	return RcScriptWrap( CBaseEntity::Instance( p ) );
}

static void Fire( const RcString &s, RcEnt *by )
{
	CBaseEntity *q = by ? by->Get() : NULL;
	if ( s.empty() || s.length() > 63 )
		return;
	if ( !q )
		q = CBaseEntity::Instance( INDEXENT( 0 ) );
	FireTargets( STRING( RcKeep( s.c_str() ) ), q, q, USE_TOGGLE, 0 );
}

static CBasePlayer *PlayerAt( int i )
{
	CBaseEntity *p = i >= 1 && i <= gpGlobals->maxClients ? UTIL_PlayerByIndex( i ) : NULL;
	return p && p->IsPlayer() && p->pev->fuser4 == 0 ? (CBasePlayer *)p : NULL;	// fuser4 1: one who left
}

static CScriptArray *Players( void )
{
	asIScriptContext *ctx = asGetActiveContext();
	if ( !ctx )
		return NULL;
	CScriptArray *a = CScriptArray::Create( ctx->GetEngine()->GetTypeInfoByDecl( "array<Player@>" ) );
	for ( int i = 1; a && i <= gpGlobals->maxClients; i++ )
	{
		RcEnt *e = RcScriptWrap( PlayerAt( i ) );
		if ( e )
			a->InsertLast( &e );
	}
	return a;
}

static RcEnt *AnyPlayer( void )
{
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *p = PlayerAt( i );
		if ( p && p->IsAlive() )
			return RcScriptWrap( p );
	}
	return NULL;
}

static RcEnt *NearestPlayer( const Vector &v )
{
	CBasePlayer *pBest = NULL;
	float flBest = 1e30f;
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *p = PlayerAt( i );
		if ( !p || !p->IsAlive() )
			continue;
		float d = VecLen( VecSub( p->pev->origin, v ) );
		if ( d < flBest )
		{
			flBest = d;
			pBest = p;
		}
	}
	return RcScriptWrap( pBest );
}

//-----------------------------------------------------------------------------
// assets, the game, random, timers, the Store
//-----------------------------------------------------------------------------
static bool Precaching( const char *pszWhat )
{
	if ( RcLoading() )
		return true;
	RcThrow( "%s works only in OnPrecache", pszWhat );
	return false;
}

static void PrecacheSnd( const RcString &s )
{
	if ( !Precaching( "PrecacheSound" ) || RcAssetKnown( s.c_str(), true ) )
		return;
	RcString path = RcString( "sound/" ) + s;
	if ( !FileOk( s ) || !Ends( s, ".wav" ) || !GameFile( path ) )
		RcThrow( "there is no sound/%s", s.c_str() );
	else
	{
		string_t i = RcKeep( s.c_str() );
		if ( i )
			PRECACHE_SOUND( (char *)STRING( i ) );
	}
}

static void PrecacheMdl( const RcString &s )
{
	if ( !Precaching( "PrecacheModel" ) || RcAssetKnown( s.c_str(), false ) )
		return;
	if ( !FileOk( s ) || !( Ends( s, ".mdl" ) || Ends( s, ".spr" ) ) || !GameFile( s ) )
		RcThrow( "there is no model %s", s.c_str() );
	else
	{
		string_t i = RcKeep( s.c_str() );
		if ( i )
			PRECACHE_MODEL( (char *)STRING( i ) );
	}
}

static void PrecacheEnt( const RcString &s )
{
	if ( !Precaching( "PrecacheEntity" ) || RcClassKnown( s.c_str() ) )
		return;
	if ( s.empty() || s.length() > 63 || Starts( s, "player" ) || Starts( s, "worldspawn" ) )
	{
		RcThrow( "there is no entity %s", s.c_str() );
		return;
	}
	string_t i = RcKeep( s.c_str() );
	edict_t *p = i ? CREATE_NAMED_ENTITY( i ) : NULL;
	if ( FNullEnt( p ) )
	{
		RcThrow( "there is no entity %s", s.c_str() );
		return;
	}
	REMOVE_ENTITY( p );
	if ( Starts( s, "weapon_" ) )
		UTIL_PrecacheOtherWeapon( STRING( i ) );
	else
		UTIL_PrecacheOther( STRING( i ) );
}

static void Print( const RcString &s ) { RcSay( "%.400s", s.c_str() ); }
static int RandomInt( int a, int b ) { return a <= b ? RANDOM_LONG( a, b ) : RANDOM_LONG( b, a ); }
static float RandomFlt( float a, float b ) { return Finite( a ) && Finite( b ) ? RANDOM_FLOAT( a, b ) : 0; }

static void Shake( const Vector &v, float amp, float freq, float sec, float radius )
{
	if ( PosOk( v ) && RcMessageAllowed() )
		UTIL_ScreenShake( v, Clamp( amp, 0, 16 ), Clamp( freq, 0, 255 ), Clamp( sec, 0, 16 ), Clamp( radius, 0, 16384 ) );
}

static RcString GameMap( void ) { return RcString( STRING( gpGlobals->mapname ) ); }
static RcString GameCampaign( void ) { return RcString( RcCampaignFolder() ); }
static float GameTime( void ) { return gpGlobals->time; }
static int GameDifficulty( void )
{
	int i = (int)CVAR_GET_FLOAT( "difficulty" );
	return i >= 1 && i <= 4 ? i : 2;
}
static bool GameCoop( void ) { return gpGlobals->maxClients > 1; }

static void GameChange( const RcString &map, const RcString &landmark )
{
	if ( RcLoading() )
	{
		RcThrow( "ChangeLevel does not work while the map loads" );
		return;
	}
	char szMap[32], szMark[32];
	if ( map.length() > 31 || landmark.length() > 31 || !UTIL_RcPlainName( map.c_str() ) || ( !landmark.empty() && !UTIL_RcPlainName( landmark.c_str() ) ) ||
		!IS_MAP_VALID( (char *)map.c_str() ) )
	{
		RcThrow( "there is no map %s", map.c_str() );
		return;
	}
	strcpy( szMap, map.c_str() );
	strcpy( szMark, landmark.c_str() );
	CHANGE_LEVEL( szMap, szMark );
}

static int TimerAfter( float s, asIScriptFunction *f )
{
	int id = RcTimerAdd( f, s, false );
	if ( f )
		f->Release();
	return id;
}
static int TimerEvery( float s, asIScriptFunction *f )
{
	int id = RcTimerAdd( f, s, true );
	if ( f )
		f->Release();
	return id;
}

static std::string StoreFind( const RcString &k, bool *pFound = NULL )
{
	std::map<std::string, std::string>::iterator it = g_RcStore.find( std::string( k.c_str() ) );
	if ( pFound )
		*pFound = it != g_RcStore.end();
	return it == g_RcStore.end() ? std::string() : it->second;
}
static bool StoreHas( const RcString &k )
{
	bool b;
	StoreFind( k, &b );
	return b;
}
static void StoreSetText( const RcString &k, const RcString &v )
{
	if ( k.empty() || k.length() > 31 )
		RcThrow( "a Store name has 1 to 31 characters" );
	else if ( v.length() > 127 )
		RcThrow( "a Store text has at most 127 characters" );
	else if ( g_RcStore.size() >= 128 && !StoreHas( k ) )
		RcThrow( "the Store holds at most 128 names" );
	else
		g_RcStore[k.c_str()] = v.c_str();
}
static RcString StoreText( const RcString &k, const RcString &def )
{
	bool b;
	std::string s = StoreFind( k, &b );
	return b ? RcString( s.c_str() ) : def;
}
static int StoreInt( const RcString &k, int def )
{
	bool b;
	std::string s = StoreFind( k, &b );
	return b ? atoi( s.c_str() ) : def;
}
static void StoreSetInt( const RcString &k, int v )
{
	char sz[16];
	sprintf( sz, "%d", v );
	StoreSetText( k, sz );
}
static float StoreFloat( const RcString &k, float def )
{
	bool b;
	std::string s = StoreFind( k, &b );
	return b ? (float)atof( s.c_str() ) : def;
}
static void StoreSetFloat( const RcString &k, float v )
{
	char sz[64];
	sprintf( sz, "%.9g", v );
	StoreSetText( k, sz );
}
static bool StoreBool( const RcString &k, bool def )
{
	bool b;
	std::string s = StoreFind( k, &b );
	return b ? atoi( s.c_str() ) != 0 : def;
}
static void StoreSetBool( const RcString &k, bool v ) { StoreSetText( k, v ? "1" : "0" ); }
static void StoreRemove( const RcString &k ) { g_RcStore.erase( std::string( k.c_str() ) ); }

//-----------------------------------------------------------------------------
// B606: pages, a player's own RmlUi pages (client.dll rc_rml.cpp, docs/scripting.md "Pages"). A page is an .rml file
// of the campaign's resource/rml folder; the script opens and closes it for one player, changes its elements by their
// id, and hears what its buttons send in OnPage. Each call is one message to that player, or a few for a long text:
// a user message carries 192 bytes, so a text longer than fits goes ahead in parts the client puts together
//-----------------------------------------------------------------------------
int gmsgRcPage;	// player.cpp registers it
enum { RC_PAGE_OPEN = 1, RC_PAGE_CLOSE, RC_PAGE_TEXT, RC_PAGE_RML, RC_PAGE_CLASS, RC_PAGE_ATTR, RC_PAGE_PART };
#define RC_PAGE_TEXT_MAX	4000

// letters, digits, _ and - (an id, a class, an attribute); a page also takes / and . and ends in .rml
static bool PageWord( const RcString &s, bool bPage )
{
	if ( s.empty() || s.length() > 63 || ( bPage && ( !Ends( s, ".rml" ) || s.find( ".." ) != RcString::npos || s[0] == '/' ) ) )
		return false;
	for ( size_t i = 0; i < s.length(); i++ )
	{
		unsigned char c = (unsigned char)s[i];
		if ( !isalnum( c ) && c != '_' && c != '-' && !( bPage && ( c == '/' || c == '.' ) ) )
			return false;
	}
	return true;
}

static void PageSend( CBasePlayer *p, int op, const char *a, const char *b, const char *pszText, int flag )
{
	if ( !p || !gmsgRcPage )
		return;
	std::string text = pszText ? pszText : "";
	if ( text.length() > RC_PAGE_TEXT_MAX )
	{
		RcThrow( "a page text has %d characters, more than %d", (int)text.length(), RC_PAGE_TEXT_MAX );
		return;
	}
	const char *pszLast = "";
	if ( strlen( a ) + strlen( b ) + text.length() > 160 )
	{
		for ( size_t pos = 0; pos < text.length(); pos += 150 )
		{
			if ( !RcMessageAllowed() )
				return;
			MESSAGE_BEGIN( MSG_ONE, gmsgRcPage, NULL, p->edict() );
				WRITE_BYTE( RC_PAGE_PART );
				WRITE_STRING( text.substr( pos, 150 ).c_str() );
			MESSAGE_END();
		}
	}
	else
		pszLast = text.c_str();
	if ( !RcMessageAllowed() )
		return;
	MESSAGE_BEGIN( MSG_ONE, gmsgRcPage, NULL, p->edict() );
		WRITE_BYTE( op );
		WRITE_STRING( a );
		WRITE_STRING( b );
		WRITE_STRING( pszLast );
		WRITE_BYTE( flag );
	MESSAGE_END();
}

static bool PageCheck( const RcString &s, bool bPage, const char *pszWhat )
{
	if ( PageWord( s, bPage ) )
		return true;
	RcThrow( bPage ? "%s is not a page name: a file of resource/rml ending in .rml, letters, digits, _ - . and /" :
		"%s is not %s: up to 63 letters, digits, _ and -", s.c_str(), pszWhat );
	return false;
}

static void PageOpen( RcEnt *e, const RcString &page, bool bCursor )
{
	if ( e->Player() && PageCheck( page, true, "" ) )
		PageSend( e->Player(), RC_PAGE_OPEN, page.c_str(), "", "", bCursor ? 1 : 0 );
}
static void PageClose( RcEnt *e, const RcString &page )
{
	if ( e->Player() && ( page.empty() || PageCheck( page, true, "" ) ) )
		PageSend( e->Player(), RC_PAGE_CLOSE, page.c_str(), "", "", 0 );
}
static void PageText( RcEnt *e, const RcString &id, const RcString &text )
{
	if ( e->Player() && PageCheck( id, false, "an id" ) )
		PageSend( e->Player(), RC_PAGE_TEXT, id.c_str(), "", text.c_str(), 0 );
}
static void PageRml( RcEnt *e, const RcString &id, const RcString &rml )
{
	if ( e->Player() && PageCheck( id, false, "an id" ) )
		PageSend( e->Player(), RC_PAGE_RML, id.c_str(), "", rml.c_str(), 0 );
}
static void PageClass( RcEnt *e, const RcString &id, const RcString &name, bool bOn )
{
	if ( e->Player() && PageCheck( id, false, "an id" ) && PageCheck( name, false, "a class name" ) )
		PageSend( e->Player(), RC_PAGE_CLASS, id.c_str(), name.c_str(), "", bOn ? 1 : 0 );
}
static void PageAttr( RcEnt *e, const RcString &id, const RcString &name, const RcString &value )
{
	if ( e->Player() && PageCheck( id, false, "an id" ) && PageCheck( name, false, "an attribute name" ) )
		PageSend( e->Player(), RC_PAGE_ATTR, id.c_str(), name.c_str(), value.c_str(), 0 );
}

//-----------------------------------------------------------------------------
// the registration
//-----------------------------------------------------------------------------
static asIScriptEngine *s_e;

static void G( const char *group, const char *ns, const char *decl, const asSFuncPtr &f, const char *doc )
{
	s_e->SetDefaultNamespace( ns );
	RcCheck( s_e->RegisterGlobalFunction( decl, f, asCALL_CDECL ), decl );
	s_e->SetDefaultNamespace( "" );
	RcDocAdd( group, "", ns, decl, doc );
}

static void M( const char *group, const char *type, const char *decl, const asSFuncPtr &f, const char *doc, asDWORD conv = asCALL_CDECL_OBJFIRST )
{
	RcCheck( s_e->RegisterObjectMethod( type, decl, f, conv ), decl );
	RcDocAdd( group, type, "", decl, doc );
}

// a method of both Entity and Player
static void E( const char *decl, const asSFuncPtr &f, const char *doc )
{
	RcCheck( s_e->RegisterObjectMethod( "Player", decl, f, asCALL_CDECL_OBJFIRST ), decl );
	M( "Entity", "Entity", decl, f, doc );
}

// a value of both, read as x.name and, with a set function, written
static void P( const char *type, const char *name, const asSFuncPtr &get, const asSFuncPtr *set, const char *doc )
{
	char sz[160];
	std::string t = type;
	bool bRef = t == "string" || t == "Vector";
	for ( int i = 0; i < 2; i++ )
	{
		const char *pszClass = i ? "Player" : "Entity";
		_snprintf( sz, sizeof( sz ), "%s get_%s() const property", type, name );
		RcCheck( s_e->RegisterObjectMethod( pszClass, sz, get, asCALL_CDECL_OBJFIRST ), sz );
		if ( set )
		{
			_snprintf( sz, sizeof( sz ), "void set_%s(%s%s%s) property", name, bRef ? "const " : "", type, bRef ? " &in" : "" );
			RcCheck( s_e->RegisterObjectMethod( pszClass, sz, *set, asCALL_CDECL_OBJLAST ), sz );
		}
	}
	_snprintf( sz, sizeof( sz ), "%s %s%s", type, name, set ? "" : " (read only)" );
	RcDocAdd( "Entity", "Entity", "", sz, doc );
}
#define F( fn )	asFUNCTION( fn )
#define RW( type, name, get, set, doc )	{ asSFuncPtr s = F( set ); P( type, name, F( get ), &s, doc ); }
#define RO( type, name, get, doc )		P( type, name, F( get ), NULL, doc )

void RcScriptRegisterApi( asIScriptEngine *e )
{
	s_e = e;

	RcCheck( e->RegisterObjectType( "Vector", sizeof( Vector ), asOBJ_VALUE | asOBJ_POD | asOBJ_APP_CLASS_ALLFLOATS | asGetTypeTraits<Vector>() ), "Vector" );
	RcCheck( e->RegisterObjectProperty( "Vector", "float x", asOFFSET( Vector, x ) ), "x" );
	RcCheck( e->RegisterObjectProperty( "Vector", "float y", asOFFSET( Vector, y ) ), "y" );
	RcCheck( e->RegisterObjectProperty( "Vector", "float z", asOFFSET( Vector, z ) ), "z" );
	RcCheck( e->RegisterObjectBehaviour( "Vector", asBEHAVE_CONSTRUCT, "void f()", F( VecNew ), asCALL_CDECL_OBJLAST ), "Vector()" );
	RcCheck( e->RegisterObjectBehaviour( "Vector", asBEHAVE_CONSTRUCT, "void f(const Vector &in)", F( VecCopy ), asCALL_CDECL_OBJLAST ), "Vector(Vector)" );
	RcCheck( e->RegisterObjectBehaviour( "Vector", asBEHAVE_CONSTRUCT, "void f(float x, float y, float z)", F( VecNew3 ), asCALL_CDECL_OBJLAST ), "Vector(x, y, z)" );
	RcCheck( e->RegisterObjectMethod( "Vector", "Vector &opAssign(const Vector &in)", F( VecAssign ), asCALL_CDECL_OBJLAST ), "Vector =" );
	RcCheck( e->RegisterObjectMethod( "Vector", "Vector &opAddAssign(const Vector &in)", F( VecAddTo ), asCALL_CDECL_OBJLAST ), "Vector +=" );
	RcCheck( e->RegisterObjectMethod( "Vector", "Vector &opSubAssign(const Vector &in)", F( VecSubTo ), asCALL_CDECL_OBJLAST ), "Vector -=" );
	RcCheck( e->RegisterObjectMethod( "Vector", "Vector opAdd(const Vector &in) const", F( VecAdd ), asCALL_CDECL_OBJFIRST ), "Vector +" );
	RcCheck( e->RegisterObjectMethod( "Vector", "Vector opSub(const Vector &in) const", F( VecSub ), asCALL_CDECL_OBJFIRST ), "Vector -" );
	RcCheck( e->RegisterObjectMethod( "Vector", "Vector opMul(float) const", F( VecMul ), asCALL_CDECL_OBJFIRST ), "Vector *" );
	RcCheck( e->RegisterObjectMethod( "Vector", "Vector opDiv(float) const", F( VecDiv ), asCALL_CDECL_OBJFIRST ), "Vector /" );
	RcCheck( e->RegisterObjectMethod( "Vector", "Vector opNeg() const", F( VecNeg ), asCALL_CDECL_OBJFIRST ), "-Vector" );
	RcCheck( e->RegisterObjectMethod( "Vector", "bool opEquals(const Vector &in) const", F( VecEq ), asCALL_CDECL_OBJFIRST ), "Vector ==" );

	static const char *s_pszTypes[2] = { "Entity", "Player" };
	for ( int i = 0; i < 2; i++ )
		RcCheck( e->RegisterObjectType( s_pszTypes[i], 0, asOBJ_REF ), s_pszTypes[i] );
	for ( int i = 0; i < 2; i++ )
	{
		RcCheck( e->RegisterObjectBehaviour( s_pszTypes[i], asBEHAVE_ADDREF, "void f()", asMETHOD( RcEnt, AddRef ), asCALL_THISCALL ), "AddRef" );
		RcCheck( e->RegisterObjectBehaviour( s_pszTypes[i], asBEHAVE_RELEASE, "void f()", asMETHOD( RcEnt, Release ), asCALL_THISCALL ), "Release" );
	}
	RcCheck( e->RegisterObjectMethod( "Player", "Entity@+ opImplCast()", F( PlayerToEnt ), asCALL_CDECL_OBJFIRST ), "Player to Entity" );
	RcCheck( e->RegisterObjectMethod( "Entity", "Player@+ opCast()", F( EntToPlayer ), asCALL_CDECL_OBJFIRST ), "Entity to Player" );
	RcCheck( e->RegisterFuncdef( "void TimerFunc()" ), "TimerFunc" );

	// finding things
	G( "Finding entities", "", "Entity@+ FindByName(const string &in name, Entity@+ after = null)", F( FindByName ), "The first entity with that name in Hammer (its targetname), or null. Give the last one found as after to get the next." );
	G( "Finding entities", "", "Entity@+ FindByClass(const string &in classname, Entity@+ after = null)", F( FindByClass ), "The same by class, for example `monster_slower`." );
	G( "Finding entities", "", "Entity@+ FindInSphere(const Vector &in center, float radius, Entity@+ after = null)", F( FindInSphere ), "The same for what is within radius units of a point." );
	G( "Finding entities", "", "array<Player@>@ GetPlayers()", F( Players ), "Every player in the game, dead ones too. In single player there is one." );
	G( "Finding entities", "", "Player@+ GetPlayer()", F( AnyPlayer ), "The player in single player, the first living one in co-op, or null." );
	G( "Finding entities", "", "Player@+ GetNearestPlayer(const Vector &in point)", F( NearestPlayer ), "The living player nearest to a point, or null." );

	// making things happen
	G( "Making things happen", "", "void FireTargets(const string &in name, Entity@+ activator = null)", F( Fire ), "Triggers everything with that name, as a button's target does." );
	G( "Making things happen", "", "Entity@+ CreateEntity(const string &in classname, const Vector &in origin, const Vector &in angles = Vector(0, 0, 0))", F( CreateEnt ), "A new entity. Set its keys with `SetKey`, then call `Spawn`. Its class has to be in the map or asked for with `PrecacheEntity`." );
	G( "Making things happen", "", "void ShakeScreen(const Vector &in center, float amplitude, float frequency, float seconds, float radius)", F( Shake ), "Shakes the view of the players within radius units. Amplitude is 0 to 16." );
	G( "Making things happen", "", "void ShowTextAll(const string &in text, float seconds = 4, float y = 0.7, const Vector &in color = Vector(220, 220, 220), float x = -1)", F( TextAll ), "Text on every player's screen. x and y go from 0 to 1, -1 is the middle; color is red, green and blue from 0 to 255." );
	G( "Making things happen", "", "void ShowMessageAll(const string &in text)", F( MessageAll ), "A line in the game's own message style for every player." );

	// Entity
	RO( "bool", "valid", EntValid, "False once it is gone. Everything else then does nothing and reads the last known name, class and place." );
	RO( "bool", "alive", EntAlive, "It has life left." );
	RO( "bool", "isPlayer", EntIsPlayer, "It is a player; `cast<Player>(entity)` gives it as one, or null." );
	RO( "bool", "isMonster", EntIsMonster, "It is a monster." );
	RO( "string", "classname", EntClass, "Its class, for example `func_door`." );
	RW( "string", "name", EntName, EntSetName, "Its name in Hammer (targetname); for a player the player's name, which a script cannot change." );
	RW( "Vector", "origin", EntOrigin, EntSetOrigin, "Where it is. Setting it moves it there at once; for a player it is a teleport. A brush entity's is where it moved from its place in Hammer." );
	RO( "Vector", "center", EntCenter, "The middle of its box: the right one for doors and other brush entities." );
	RW( "Vector", "angles", EntAngles, EntSetAngles, "Where it faces: pitch, yaw, roll. For a player, the view." );
	RW( "Vector", "velocity", EntVelocity, EntSetVelocity, "Its speed in units a second." );
	RW( "float", "health", EntHealth, EntSetHealth, "Its health, at least 1: use `Damage` to kill." );
	RO( "float", "maxHealth", EntMaxHealth, "The most health it can have." );
	RW( "bool", "visible", EntVisible, EntSetVisible, "Drawn or not. A hidden one still blocks the way." );
	E( "void Use(Entity@+ activator = null)", F( EntUse ), "Triggers it, as something that targets it does." );
	E( "void Damage(float amount, Entity@+ attacker = null)", F( EntDamage ), "Hurts it, and kills it when nothing is left." );
	E( "void Remove()", F( EntRemove ), "Takes it out of the map. Not for players." );
	E( "float Distance(Entity@+ other) const", F( EntDistance ), "How far the other one is, in units." );
	E( "bool CanSee(Entity@+ other) const", F( EntCanSee ), "No wall is between the two." );
	E( "void PlaySound(const string &in file, float volume = 1, float attenuation = 0.8, int pitch = 100)", F( EntPlaySound ), "Plays a .wav of the sound folder from it. Attenuation 0 is heard everywhere. The sound has to be asked for with `PrecacheSound`." );
	E( "void SetModel(const string &in file)", F( EntSetModel ), "Another model, asked for with `PrecacheModel`." );
	E( "string GetKey(const string &in key) const", F( EntGetKey ), "A common key as text: target, message, spawnflags, speed, skin, body, renderamt... Empty for one that is not kept." );
	M( "Entity", "Entity", "Entity@+ SetKey(const string &in key, const string &in value)", F( EntSetKey ), "Sets a key as Hammer would. Most keys only count before `Spawn`." );
	M( "Entity", "Entity", "Entity@+ Spawn()", F( EntSpawn ), "Puts an entity made with `CreateEntity` into the map." );

	// Player
	RcDocAdd( "Player", "Player", "", "everything of Entity", "A player can be used wherever an Entity is asked for." );
	M( "Player", "Player", "int get_number() const property", F( PlayerNumber ), "`player.number`: 1 to 32, the same all the time a player stays." );
	M( "Player", "Player", "bool Give(const string &in item)", F( PlayerGive ), "A weapon (`weapon_glock`), ammo (`ammo_glock`) or a thing for the inventory (`inventoryitems/apartmentkey.txt`). False when the inventory is full." );
	M( "Player", "Player", "bool Has(const string &in item) const", F( PlayerHas ), "Carries that weapon or inventory thing." );
	M( "Player", "Player", "bool Take(const string &in item)", F( PlayerTake ), "Takes an inventory thing away; false when the player has none." );
	M( "Player", "Player", "void ShowText(const string &in text, float seconds = 4, float y = 0.7, const Vector &in color = Vector(220, 220, 220), float x = -1)", F( PlayerText ), "Text on this player's screen; see `ShowTextAll`." );
	M( "Player", "Player", "void ShowMessage(const string &in text)", F( PlayerMessage ), "A line in the game's own message style." );
	M( "Player", "Player", "void ShowHint(const string &in key)", F( PlayerHint ), "A hint of `txtfiles/hints.txt`, once for each player. A campaign can have that file in its folder." );
	M( "Player", "Player", "void SetObjective(const string &in key)", F( PlayerObjective ), "The current objective, by its name in `txtfiles/hints.txt`." );
	M( "Player", "Player", "void FadeOut(float seconds, const Vector &in color = Vector(0, 0, 0))", F( PlayerFadeOut ), "The screen goes to a color and stays there until `FadeIn`." );
	M( "Player", "Player", "void FadeIn(float seconds, const Vector &in color = Vector(0, 0, 0))", F( PlayerFadeIn ), "The screen comes back from a color." );
	M( "Player", "Player", "void PlayMusic(const string &in file, bool loop = false, float fade = 1)", F( PlayerMusic ), "Plays an .mp3 of the mp3 folder (`aphall1.mp3`); a campaign can have its own mp3 folder." );
	M( "Player", "Player", "void StopMusic(float fade = 1)", F( PlayerStopMusic ), "Stops the music." );
	M( "Player", "Player", "void SetControl(bool on)", F( PlayerControl ), "False holds the player in place, true lets go. Always give it back." );

	// B606: pages
	M( "Pages", "Player", "void OpenPage(const string &in page, bool cursor = true)", F( PageOpen ), "Shows a page of the campaign's `resource/rml` folder (`shop.rml`) to this player. With the cursor the player uses it with the mouse and the game waits (a shop, a keypad); without, it only shows over the game (a boss bar, a counter). Script API 2." );
	M( "Pages", "Player", "void ClosePage(const string &in page = \"\")", F( PageClose ), "Closes that page, or every page of the scripts without a name. Pages close by themselves when a map starts: open them again in `OnMapStart` and `OnMapRestore`." );
	M( "Pages", "Player", "void SetPageText(const string &in id, const string &in text)", F( PageText ), "The text of the element with that id (`<span id=\"money\"/>`), shown as it is. Up to 4000 characters." );
	M( "Pages", "Player", "void SetPageRml(const string &in id, const string &in rml)", F( PageRml ), "The content of that element as RML: elements, classes, buttons with `onclick=\"send ...\"`. Up to 4000 characters." );
	M( "Pages", "Player", "void SetPageClass(const string &in id, const string &in name, bool on = true)", F( PageClass ), "Puts a class on that element or takes it off, for the page's style sheet to show it differently (`hidden`, `selected`)." );
	M( "Pages", "Player", "void SetPageAttribute(const string &in id, const string &in name, const string &in value)", F( PageAttr ), "Sets an attribute of that element: `value` of an input, `src` of a picture, `style`." );

	// timers
	G( "Timers", "Timer", "int After(float seconds, TimerFunc@ func)", F( TimerAfter ), "Calls a function of yours (`void Name()`) once, later: `Timer::After(3, @Name)`. Gives a number for `Stop`. Timers end with the map and are not in saves." );
	G( "Timers", "Timer", "int Every(float seconds, TimerFunc@ func)", F( TimerEvery ), "The same again and again." );
	G( "Timers", "Timer", "void Stop(int timer)", F( RcTimerStop ), "Ends a timer." );

	// the Store
	G( "The Store", "Store", "void SetInt(const string &in name, int value)", F( StoreSetInt ), "Keeps a whole number under a name of up to 31 characters. The Store goes through level changes and into saves; a new game empties it. It holds 128 names." );
	G( "The Store", "Store", "int GetInt(const string &in name, int missing = 0)", F( StoreInt ), "Reads it, or gives missing when there is none." );
	G( "The Store", "Store", "void SetFloat(const string &in name, float value)", F( StoreSetFloat ), "The same for a number with decimals." );
	G( "The Store", "Store", "float GetFloat(const string &in name, float missing = 0)", F( StoreFloat ), "Reads it." );
	G( "The Store", "Store", "void SetBool(const string &in name, bool value)", F( StoreSetBool ), "The same for true and false." );
	G( "The Store", "Store", "bool GetBool(const string &in name, bool missing = false)", F( StoreBool ), "Reads it." );
	G( "The Store", "Store", "void SetText(const string &in name, const string &in value)", F( StoreSetText ), "The same for a text of up to 127 characters." );
	G( "The Store", "Store", "string GetText(const string &in name, const string &in missing = \"\")", F( StoreText ), "Reads it." );
	G( "The Store", "Store", "bool Has(const string &in name)", F( StoreHas ), "Something is kept under that name." );
	G( "The Store", "Store", "void Remove(const string &in name)", F( StoreRemove ), "Forgets it." );

	// assets
	G( "Loading assets", "", "void PrecacheSound(const string &in file)", F( PrecacheSnd ), "Loads a .wav of the sound folder (`doors/open.wav`) with the map. Only in `OnPrecache`." );
	G( "Loading assets", "", "void PrecacheModel(const string &in file)", F( PrecacheMdl ), "Loads a model or sprite (`models/props/box.mdl`). Only in `OnPrecache`." );
	G( "Loading assets", "", "void PrecacheEntity(const string &in classname)", F( PrecacheEnt ), "Loads what a class needs, so `CreateEntity` and `Give` can use it. Only in `OnPrecache`." );

	// the game
	G( "The game", "Game", "string MapName()", F( GameMap ), "The map's name." );
	G( "The game", "Game", "string Campaign()", F( GameCampaign ), "The campaign's folder." );
	G( "The game", "Game", "float Time()", F( GameTime ), "Seconds of play on this map." );
	G( "The game", "Game", "int Difficulty()", F( GameDifficulty ), "1 easy, 2 medium, 3 difficult, 4 nightmare." );
	G( "The game", "Game", "bool IsCoop()", F( GameCoop ), "More than one player can be in this game." );
	G( "The game", "Game", "void ChangeLevel(const string &in map, const string &in landmark = \"\")", F( GameChange ), "Goes to another map. With the name of an info_landmark both maps have, the players keep their things and places as with a trigger_changelevel." );
	G( "The game", "", "void Print(const string &in text)", F( Print ), "A line in the console, for you." );
	G( "The game", "", "int Random(int from, int to)", F( RandomInt ), "A whole number between the two, both included." );
	G( "The game", "", "float RandomFloat(float from, float to)", F( RandomFlt ), "A number between the two." );

	// Vector
	M( "Vector", "Vector", "float Length() const", F( VecLen ), "`Vector(x, y, z)` has x, y and z, and `+`, `-`, `*` and `/`. This is its length." );
	M( "Vector", "Vector", "Vector Normalized() const", F( VecNorm ), "The same direction with length 1." );
	M( "Vector", "Vector", "float Dot(const Vector &in other) const", F( VecDot ), "The dot product." );
	M( "Vector", "Vector", "string ToString() const", F( VecText ), "\"x y z\", as Hammer writes it." );
}
