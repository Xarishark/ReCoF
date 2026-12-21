// ReCoF custom campaigns, client part (B575)
//
// A campaign is a maps/*.custom file (firstmap, description, author). Vanilla Cry of Fear has every campaign extracted
// into cryoffear/ itself; ReCoF also lists campaigns kept in a folder of their own, cryoffear/custom/<folder>/, laid
// out like cryoffear/ (a zip with a cryoffear/ folder at its top works as it is: custom/<folder>/cryoffear/). While
// such a campaign runs, the rc_campaign cvar names its folder and hw.dll keeps the folder in the search path ahead of
// cryoffear (rc_campaign.c, B574).
//
// Each campaign has its own five save slots: SAVE/<key>_cofsave<n>.sav and cryoffear/SAVE/<key>_saveinfo<n>.cof,
// where the key is the folder's name, or the .custom file's name for a campaign in maps/. The main game keeps
// cofsave<n> and saveinfo<n>.cof.
//
// "Picked" is the campaign the menus show slots for and the next new game or load is for; "running" is the one whose
// game is loaded. The main menu picks (New Game and Load Game the main game, the campaign list a campaign), a new game
// or a load applies the pick, and the screens a game opens (a save point, the game over screen) pick the running one.

#include "hud.h"
#include "cl_util.h"
#include "rc_campaign.h"

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <windows.h>

static char s_szPickFolder[RC_CAMPAIGN_FOLDER], s_szPickKey[RC_CAMPAIGN_KEY];
static char s_szRunFolder[RC_CAMPAIGN_FOLDER], s_szRunKey[RC_CAMPAIGN_KEY];

static void RcCopy( char *pszTo, const char *pszFrom, int len )
{
	strncpy( pszTo, pszFrom ? pszFrom : "", len - 1 );
	pszTo[len - 1] = 0;
}

void RcCampaign_MakeKey( const char *pszFrom, char *pszKey )
{
	int n = 0;
	for ( ; *pszFrom && *pszFrom != '/' && n < RC_CAMPAIGN_KEY - 1; pszFrom++ )
	{
		unsigned char c = (unsigned char)*pszFrom;
		pszKey[n++] = ( c < 128 && isalnum( c ) ) ? (char)tolower( c ) : '_';
	}
	pszKey[n] = 0;
}

void RcCampaign_Pick( const char *pszFolder, const char *pszKey )
{
	RcCopy( s_szPickFolder, pszFolder, sizeof( s_szPickFolder ) );
	RcCopy( s_szPickKey, pszKey, sizeof( s_szPickKey ) );
}

void RcCampaign_PickRunning( void )
{
	// ReCoF (B611): a campaign started from the console (rc_campaign <folder>, then map) was never picked in a menu, so
	// its saves went to the main game's slots; the running one is the folder the engine has mounted. A campaign in
	// maps/ has no folder and keeps its key.
	const char *pszMounted = gEngfuncs.pfnGetCvarString( "rc_campaign" );
	if ( pszMounted && pszMounted[0] && stricmp( pszMounted, s_szRunFolder ) )
	{
		RcCopy( s_szRunFolder, pszMounted, sizeof( s_szRunFolder ) );
		RcCampaign_MakeKey( pszMounted, s_szRunKey );
		if ( !s_szRunKey[0] )
			strcpy( s_szRunKey, "campaign" );
	}
	else if ( ( !pszMounted || !pszMounted[0] ) && s_szRunFolder[0] )
	{
		s_szRunFolder[0] = 0;	// the folder campaign was left from the console: the main game runs
		s_szRunKey[0] = 0;
	}

	RcCampaign_Pick( s_szRunFolder, s_szRunKey );
}

void RcCampaign_Apply( void )
{
	RcCopy( s_szRunFolder, s_szPickFolder, sizeof( s_szRunFolder ) );
	RcCopy( s_szRunKey, s_szPickKey, sizeof( s_szRunKey ) );
	// through the console: the engine runs it at the start of the next frame, before the server reads the load or
	// the map command that follows
	char szCmd[RC_CAMPAIGN_FOLDER + 24];
	_snprintf( szCmd, sizeof( szCmd ) - 1, "rc_campaign \"%s\"\n", s_szRunFolder );
	szCmd[sizeof( szCmd ) - 1] = 0;
	gEngfuncs.pfnClientCmd( szCmd );
}

const char *RcCampaign_Key( void )
{
	return s_szPickKey;
}

void RcCampaign_SaveName( int slot, char *pszOut, int len )
{
	if ( s_szPickKey[0] )
		_snprintf( pszOut, len - 1, "%s_cofsave%i", s_szPickKey, slot );
	else
		_snprintf( pszOut, len - 1, "cofsave%i", slot );
	pszOut[len - 1] = 0;
}

static void RcInfoName( const char *pszKey, int slot, char *pszOut, int len )
{
	if ( pszKey[0] )
		_snprintf( pszOut, len - 1, "%s_saveinfo%i.cof", pszKey, slot );
	else
		_snprintf( pszOut, len - 1, "saveinfo%i.cof", slot );
	pszOut[len - 1] = 0;
}

void RcCampaign_InfoName( int slot, char *pszOut, int len )
{
	RcInfoName( s_szPickKey, slot, pszOut, len );
}

int RcCampaign_SaveCount( const char *pszKey )
{
	char szName[64], szPath[MAX_PATH];
	int n = 0;
	for ( int slot = 1; slot <= 5; slot++ )
	{
		RcInfoName( pszKey, slot, szName, sizeof( szName ) );
		_snprintf( szPath, sizeof( szPath ) - 1, "%s/SAVE/%s", gEngfuncs.pfnGetGameDirectory(), szName );
		szPath[sizeof( szPath ) - 1] = 0;
		if ( GetFileAttributesA( szPath ) != INVALID_FILE_ATTRIBUTES )
			n++;
	}
	return n;
}

static char s_szMenuFolder[RC_CAMPAIGN_FOLDER];	// B605: the campaign whose own menu shows

void RcCampaign_SetMenuFolder( const char *pszFolder )
{
	RcCopy( s_szMenuFolder, pszFolder, sizeof( s_szMenuFolder ) );
}

void RcCampaign_FilePath( char *pszPath, int len )
{
	const char *pszFolder = s_szMenuFolder[0] ? s_szMenuFolder : gEngfuncs.pfnGetCvarString( "rc_campaign" );
	if ( !pszFolder || !pszFolder[0] || strstr( pszPath, "/custom/" ) || strstr( pszPath, "\\custom\\" ) )
		return;

	// the game folder's part of the path: at its start, or after a slash in a full path (mp3.cpp builds those)
	const char *pszGame = gEngfuncs.pfnGetGameDirectory();
	int nGame = strlen( pszGame ), nAt = -1;
	for ( int i = 0; pszPath[i]; i++ )
	{
		if ( ( i == 0 || pszPath[i - 1] == '/' || pszPath[i - 1] == '\\' ) && !strnicmp( pszPath + i, pszGame, nGame ) &&
			( pszPath[i + nGame] == '/' || pszPath[i + nGame] == '\\' ) )
			nAt = i + nGame;
	}
	if ( nAt < 0 )
		return;

	char szCopy[MAX_PATH];
	_snprintf( szCopy, sizeof( szCopy ) - 1, "%.*s/custom/%s%s", nAt, pszPath, pszFolder, pszPath + nAt );
	szCopy[sizeof( szCopy ) - 1] = 0;
	if ( (int)strlen( szCopy ) < len && GetFileAttributesA( szCopy ) != INVALID_FILE_ATTRIBUTES )
		strcpy( pszPath, szCopy );
}
