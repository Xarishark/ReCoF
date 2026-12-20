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
//=========================================================
// skill.cpp - code for skill level concerns
//=========================================================
#include	"extdll.h"
#include	"util.h"
#include	"skill.h"


skilldata_t	gSkillData;


//=========================================================
// take the name of a cvar, tack a digit for the skill level
// on, and return the value.of that Cvar 
//=========================================================
float GetSkillCvar( char *pName )
{
	int		iCount;
	float	flValue;
	char	szBuffer[ 64 ];
	
	iCount = sprintf( szBuffer, "%s%d",pName, gSkillData.iSkillLevel );

	flValue = CVAR_GET_FLOAT ( szBuffer );

// Wargon: Ёто сообщение не нужно. ¬ skill.cfg нулевые значени€ допустимы.
//	if ( flValue <= 0 )
//	{
//		ALERT ( at_debug, "\n\n** GetSkillCVar Got a zero for %s **\n\n", szBuffer );
//	}

	return flValue;
}

//=========================================================
// ReCoF (B601): a custom campaign's own skill.cfg. The game runs skill.cfg once, when hl.dll starts (GameDLLInit), from
// the game folder, and B592 keeps exec away from a campaign's .cfg files, so the skill.cfg a campaign ships in
// cryoffear/custom/<folder>/ was never read. Each world spawn, before the rules read the values (CWorld::Precache), a
// change of the campaign folder (rc_campaign) puts back the values the last campaign changed, then reads the new
// campaign's skill.cfg. Only the skill variables are taken from it (sk_..., and the four punch values the game's own
// skill.cfg sets), so the file can neither run a command nor change another setting. Back in the main game, or in a
// campaign without a skill.cfg, the game's values are the ones in use
//=========================================================
struct RcSkillSaved_t
{
	cvar_t	*pCvar;
	float	flValue;	// before the campaign changed it
};

static RcSkillSaved_t	*s_pRcSkillSaved;
static int				s_nRcSkillSaved, s_nRcSkillMax;
static char				s_szRcSkillFolder[64];	// the campaign whose values are set

static bool RcSkillName( const char *psz )
{
	return !strnicmp( psz, "sk_", 3 ) || !stricmp( psz, "bullet_punch_max" ) || !stricmp( psz, "bullet_punch_divide" ) ||
		!stricmp( psz, "blast_punch_max" ) || !stricmp( psz, "blast_punch_divide" );
}

static void RcSkillSet( cvar_t *pCvar, float flValue )
{
	int i;

	for ( i = 0; i < s_nRcSkillSaved; i++ )
	{
		if ( s_pRcSkillSaved[i].pCvar == pCvar )
			break;
	}
	if ( i == s_nRcSkillSaved )
	{
		if ( s_nRcSkillSaved == s_nRcSkillMax )
		{
			RcSkillSaved_t *p = (RcSkillSaved_t *)realloc( s_pRcSkillSaved, ( s_nRcSkillMax + 256 ) * sizeof( RcSkillSaved_t ) );
			if ( !p )
				return;
			s_pRcSkillSaved = p;
			s_nRcSkillMax += 256;
		}
		s_pRcSkillSaved[i].pCvar = pCvar;
		s_pRcSkillSaved[i].flValue = pCvar->value;
		s_nRcSkillSaved++;
	}
	CVAR_SET_FLOAT( pCvar->name, flValue );
}

// the next word of a line: a quoted string or a run of characters up to a space, false at the line's end or a comment
static bool RcSkillWord( const char *&p, char *pszOut, int len )
{
	int n = 0;

	while ( *p == ' ' || *p == '\t' )
		p++;
	if ( !*p || *p == '\n' || *p == '\r' || ( p[0] == '/' && p[1] == '/' ) )
		return false;
	if ( *p == '"' )
	{
		p++;
		while ( *p && *p != '"' && *p != '\n' && *p != '\r' )
		{
			if ( n < len - 1 )
				pszOut[n++] = *p;
			p++;
		}
		if ( *p == '"' )
			p++;
	}
	else
	{
		while ( *p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r' && !( p[0] == '/' && p[1] == '/' ) )
		{
			if ( n < len - 1 )
				pszOut[n++] = *p;
			p++;
		}
	}
	pszOut[n] = 0;
	return true;
}

void RcCampaign_Skill( void )
{
	const char *pszFolder = CVAR_GET_STRING( "rc_campaign" );
	char szPath[128], szName[64], szValue[64];
	int i, len = 0, nSet = 0, nRefused = 0;

	if ( !pszFolder )
		pszFolder = "";
	if ( !strcmp( pszFolder, s_szRcSkillFolder ) )
		return;

	for ( i = 0; i < s_nRcSkillSaved; i++ )
		CVAR_SET_FLOAT( s_pRcSkillSaved[i].pCvar->name, s_pRcSkillSaved[i].flValue );
	s_nRcSkillSaved = 0;
	strncpy( s_szRcSkillFolder, pszFolder, sizeof( s_szRcSkillFolder ) - 1 );
	s_szRcSkillFolder[sizeof( s_szRcSkillFolder ) - 1] = 0;
	if ( !pszFolder[0] || strlen( pszFolder ) > 64 || strstr( pszFolder, ".." ) || strchr( pszFolder, ':' ) )
		return;

	sprintf( szPath, "custom/%s/skill.cfg", pszFolder );
	char *pFile = (char *)LOAD_FILE_FOR_ME( szPath, &len );
	if ( !pFile )
		return;

	for ( const char *p = pFile; *p; )
	{
		if ( RcSkillWord( p, szName, sizeof( szName ) ) && RcSkillWord( p, szValue, sizeof( szValue ) ) )
		{
			cvar_t *pCvar = RcSkillName( szName ) ? CVAR_GET_POINTER( szName ) : NULL;
			if ( pCvar )
			{
				RcSkillSet( pCvar, atof( szValue ) );
				nSet++;
			}
			else
				nRefused++;
		}
		while ( *p && *p != '\n' )
			p++;
		if ( *p == '\n' )
			p++;
	}
	FREE_FILE( pFile );
	ALERT( at_console, "custom/%s/skill.cfg: %d skill values set", pszFolder, nSet );
	if ( nRefused )
		ALERT( at_console, ", %d other lines left out (only sk_ values are read)", nRefused );
	ALERT( at_console, "\n" );
}
