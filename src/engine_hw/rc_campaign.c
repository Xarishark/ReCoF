/*
rc_campaign.c

ReCoF custom campaigns (B574): a campaign that keeps its files in cryoffear/custom/<folder>/ is searched ahead of
cryoffear while it runs, so its maps, models, sounds and text files are found, and a file of the game that it ships
replaces the game's for that campaign only.

client.dll sets the rc_campaign cvar to the folder before it starts or loads such a campaign, and clears it for the
main game and for campaigns in maps/. The map and load commands call RcCampaign_Check, which builds the search path
again when the folder changed. Valve's filesystem writes every file to the first search path, which is the install
folder (BASE: config.cfg, SAVE/); the campaign's folder goes after it, just before the game folder
(FileSystem_SetGameDirectory), so nothing is written to another place than before.

Everything in this file lives in the .rcdata section, as rc_coop.c does, so no address in .text, .rdata, .data or .bss
that the speedrun tools read moves; no string literals.
*/
#pragma code_seg( ".rctext" )
#pragma data_seg( ".rcdata" )
#pragma bss_seg( ".rcbss" )
#pragma const_seg( ".rcdata" )

#include "quakedef.h"
#include "cvardef.h"
#include "cvar.h"
#include "host.h"
#include "mem.h"
#include "rc_campaign.h"
#include <stdio.h>

void	FS_AddSearchPath( const char *pPath, const char *pathID );	// filesystem_internal.cpp
void	GL_RcForgetModelTextures( void );	// GL_DRAW.C

static char rc_szCampaignVar[] = "rc_campaign";	// client.dll registers it (cdll_int.cpp)
static char rc_szCampaignPath[] = "%s/%s/custom/%s";
static char rc_szGameID[] = "GAME";
static char rc_szConfigPath[] = "platformconfig";	// GameUI.dll adds it at its start (CGameUI::Initialize)
static char rc_szConfigID[] = "CONFIG";
static char rc_szMounted[] = "Campaign folder: custom/%s\n";
static char rc_szUnmounted[] = "Campaign folder: none\n";
static char rc_szBasePath[] = "%s/%s";
static char rc_szGamePath[] = "%s/%s/%s";
static char rc_szRead[] = "rb";
static char rc_szBad[] = "rc_campaign: \"%s\" is not a folder name inside custom/\n";

static char rc_szCampaign[64];	// the folder in the search path now, empty for none

// a folder name inside custom/: no drive, no backslash, no parent folder, no leading slash
static int RcCampaign_Valid( const char *s )
{
	int		i;

	if ( Q_strlen( s ) >= sizeof( rc_szCampaign ) || s[0] == '/' )
		return 0;

	for ( i = 0; s[i]; i++ )
	{
		if ( s[i] == '\\' || s[i] == ':' || (unsigned char)s[i] < ' ' )
			return 0;
		if ( s[i] == '.' && s[i + 1] == '.' )
			return 0;
	}
	return 1;
}

// FileSystem_SetGameDirectory, after the install folder and before the game folder: the campaign's folder
void RcCampaign_AddPath( const char *pGameDir )
{
	char	path[MAX_PATH];

	if ( !rc_szCampaign[0] )
		return;

	_snprintf( path, sizeof( path ) - 1, rc_szCampaignPath, host_parms.basedir, pGameDir, rc_szCampaign );
	path[sizeof( path ) - 1] = 0;
	COM_FixSlashes( path );
	FS_AddSearchPath( path, rc_szGameID );
}

// Cmd_Exec_f: a configuration file runs any console command, and the game runs some by itself when a map starts (game.cfg,
// listenserver.cfg), so a campaign's folder could take the place of the player's. While a campaign is in the search
// path they are read from the install folder and the game folder alone (B592)
unsigned char *RcCampaign_LoadCfg( char *pszFileName, int *pLength )
{
	char			path[MAX_PATH];
	unsigned char	*buf;
	FILE			*f;
	int				len;

	if ( !rc_szCampaign[0] )
		return COM_LoadFileForMe( pszFileName, pLength );

	_snprintf( path, sizeof( path ) - 1, rc_szBasePath, host_parms.basedir, pszFileName );
	path[sizeof( path ) - 1] = 0;
	f = fopen( path, rc_szRead );
	if ( !f )
	{
		_snprintf( path, sizeof( path ) - 1, rc_szGamePath, host_parms.basedir, com_gamedir, pszFileName );
		path[sizeof( path ) - 1] = 0;
		f = fopen( path, rc_szRead );
	}
	if ( !f )
		return NULL;

	fseek( f, 0, SEEK_END );
	len = ftell( f );
	fseek( f, 0, SEEK_SET );
	buf = len >= 0 ? (unsigned char *)Mem_Malloc( len + 1 ) : NULL;
	if ( buf )
	{
		len = fread( buf, 1, len, f );
		buf[len] = 0;
		if ( pLength )
			*pLength = len;
	}
	fclose( f );
	return buf;
}

// Host_Map_f and Host_Load, after the client disconnected: when rc_campaign names another folder than the one in the
// search path, the search path is built again, and the models, sounds and model textures loaded through the old one
// are dropped, so they load again from the new one
void RcCampaign_Check( void )
{
	cvar_t	*v;

	v = Cvar_FindVar( rc_szCampaignVar );
	if ( !v || !Q_strcmp( v->string, rc_szCampaign ) )
		return;

	if ( !RcCampaign_Valid( v->string ) )
	{
		Con_Printf( rc_szBad, v->string );
		Cvar_Set( rc_szCampaignVar, rc_szCampaign );
		return;
	}

	Q_strcpy( rc_szCampaign, v->string );
	COM_SetupDirectories();
	FS_AddSearchPath( rc_szConfigPath, rc_szConfigID );	// the one search path added after the start
	Cache_Flush();
	GL_RcForgetModelTextures();

	if ( rc_szCampaign[0] )
		Con_Printf( rc_szMounted, rc_szCampaign );
	else
		Con_Printf( rc_szUnmounted );
}
