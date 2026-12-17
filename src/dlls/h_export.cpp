/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/
/*

===== h_export.cpp ========================================================

  Entity classes exported by Halflife.

*/

#include "extdll.h"
#include "util.h"

#include "cbase.h"
#include "rc_script.h"

// Holds engine functionality callbacks
enginefuncs_t g_engfuncs;
globalvars_t  *gpGlobals;

// ReCoF (B589): the engine puts the level's and the landmark's names into a console command as they are, so a map could
// write another command after them (trigger_changelevel and Cry of Fear's own level change entities)
static void ( *s_pfnRcChangeLevel )( char *s1, char *s2 );

static void RcChangeLevel( char *s1, char *s2 )
{
	if ( !UTIL_RcPlainName( s1 ) || ( s2 && s2[0] && !UTIL_RcPlainName( s2 ) ) )
	{
		g_engfuncs.pfnServerPrint( "ReCoF: this map's level change has a name that is not a map or a landmark\n" );
		return;
	}
	RcScript_LevelChange( s1 );	// B593
	s_pfnRcChangeLevel( s1, s2 );
}

// ReCoF (B593): what each map precaches is noted, so that an entity a campaign's script makes cannot ask the engine for
// something too late, which ends the game: it gets the error model or a silent sound instead. Without scripts every
// call goes on as it is
static int ( *s_pfnRcPrecacheModel )( char *s );
static int ( *s_pfnRcPrecacheSound )( char *s );
static int ( *s_pfnRcModelIndex )( const char *m );
static char s_szRcErrorModel[] = "models/error.mdl";	// ClientPrecache and PF_setmodel count on it too

static int RcPrecacheModel( char *s )
{
	if ( RcScript_LateAsset( s, false ) )
		return s_pfnRcModelIndex( s_szRcErrorModel );
	RcScript_NoteAsset( s, false );
	return s_pfnRcPrecacheModel( s );
}

static int RcPrecacheSound( char *s )
{
	if ( RcScript_LateAsset( s, true ) )
		return 0;
	RcScript_NoteAsset( s, true );
	return s_pfnRcPrecacheSound( s );
}

static int RcModelIndex( const char *m )
{
	return s_pfnRcModelIndex( RcScript_LateAsset( m, false ) ? s_szRcErrorModel : m );
}

static void RcWrapEngine( void )
{
	s_pfnRcChangeLevel = g_engfuncs.pfnChangeLevel;
	g_engfuncs.pfnChangeLevel = RcChangeLevel;
	s_pfnRcPrecacheModel = g_engfuncs.pfnPrecacheModel;
	g_engfuncs.pfnPrecacheModel = RcPrecacheModel;
	s_pfnRcPrecacheSound = g_engfuncs.pfnPrecacheSound;
	g_engfuncs.pfnPrecacheSound = RcPrecacheSound;
	s_pfnRcModelIndex = g_engfuncs.pfnModelIndex;
	g_engfuncs.pfnModelIndex = RcModelIndex;
}


#ifdef _WIN32

// Required DLL entry point
BOOL WINAPI DllMain(
   HINSTANCE hinstDLL,
   DWORD fdwReason,
   LPVOID lpvReserved)
{
	if      (fdwReason == DLL_PROCESS_ATTACH)
    {
    }
	else if (fdwReason == DLL_PROCESS_DETACH)
    {
    }
	return TRUE;
}

void DLLEXPORT GiveFnptrsToDll(	enginefuncs_t* pengfuncsFromEngine, globalvars_t *pGlobals )
{
	memcpy(&g_engfuncs, pengfuncsFromEngine, sizeof(enginefuncs_t));
	gpGlobals = pGlobals;
	RcWrapEngine();	// ReCoF (B589)
}


#else

extern "C" {

void GiveFnptrsToDll(	enginefuncs_t* pengfuncsFromEngine, globalvars_t *pGlobals )
{
	memcpy(&g_engfuncs, pengfuncsFromEngine, sizeof(enginefuncs_t));
	gpGlobals = pGlobals;
	RcWrapEngine();	// ReCoF (B589)
}

}

#endif
