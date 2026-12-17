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
	s_pfnRcChangeLevel( s1, s2 );
}

static void RcWrapEngine( void )
{
	s_pfnRcChangeLevel = g_engfuncs.pfnChangeLevel;
	g_engfuncs.pfnChangeLevel = RcChangeLevel;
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
