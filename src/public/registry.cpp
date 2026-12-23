//========= Copyright (c) 1996-2002, Valve LLC, All rights reserved. ============
//
// Purpose:
//
// $NoKeywords: $
//=============================================================================

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "../launcher/iregistry.h"

//-----------------------------------------------------------------------------
// Purpose: Exposes registry interface to rest of the engine
//-----------------------------------------------------------------------------
class CRegistry : public IRegistry
{
public:
							CRegistry( void );
	virtual					~CRegistry( void );

	void					Init( void );
	void					Shutdown( void );

	int						ReadInt( const char *key, int defaultValue = 0);
	void					WriteInt( const char *key, int value );

	const char				*ReadString( const char *key, const char *defaultValue = NULL );
	void					WriteString( const char *key, const char *value );

private:
	bool					m_bValid;
	HKEY					m_hKey;
};

// Expose to the engine
static CRegistry g_Registry;
IRegistry *registry = ( IRegistry * )&g_Registry;

static const char *GetGameName_guess( void );

// ReCoF: RecompLauncher starts the game with RECOMPLAUNCHER_DATA, the folder for everything the game keeps. With it
// set the values are in recof-settings.ini there, a section per registry key, and the registry is neither read nor
// written; without it nothing changes. The functions are used by sys_dll.c too.
// In ReCoF's own section after .data with the functions that use it, as rc_coop.c, so no address the speedrun tools
// read moves
#pragma code_seg( ".rctext" )
#pragma const_seg( ".rcdata" )

static const wchar_t rc_wszIniVar[] = L"RECOMPLAUNCHER_DATA";
static const wchar_t rc_wszIniFile[] = L"\\recof-settings.ini";
static const wchar_t rc_wszIniNone[] = L"\1";	// what a missing value reads as
static const char rc_szIniInt[] = "%d";

#define RC_INI_PATH		1024
#define RC_INI_TEXT		512

static bool RcIni_Path( wchar_t *path )
{
	DWORD n = GetEnvironmentVariableW( rc_wszIniVar, path, RC_INI_PATH - 32 );
	if ( !n )
		return false;
	if ( n < RC_INI_PATH - 32 )
		wcscpy( path + n, rc_wszIniFile );
	else
		path[0] = 0;	// too long for Windows: nothing is kept
	return true;
}

// 1 with the value in out, 0 when it is missing, -1 without RecompLauncher
extern "C" int RcIni_Read( const char *section, const char *key, char *out, int size )
{
	wchar_t path[RC_INI_PATH], wsection[RC_INI_TEXT], wkey[RC_INI_TEXT], wvalue[RC_INI_TEXT];
	if ( !RcIni_Path( path ) )
		return -1;

	MultiByteToWideChar( CP_ACP, 0, section, -1, wsection, RC_INI_TEXT );
	MultiByteToWideChar( CP_ACP, 0, key, -1, wkey, RC_INI_TEXT );
	if ( !path[0] )
		return 0;
	GetPrivateProfileStringW( wsection, wkey, rc_wszIniNone, wvalue, RC_INI_TEXT, path );
	return wvalue[0] != rc_wszIniNone[0] && WideCharToMultiByte( CP_ACP, 0, wvalue, -1, out, size, NULL, NULL ) != 0;
}

// 0 without RecompLauncher
extern "C" int RcIni_Write( const char *section, const char *key, const char *value )
{
	wchar_t path[RC_INI_PATH], wsection[RC_INI_TEXT], wkey[RC_INI_TEXT], wvalue[RC_INI_TEXT];
	if ( !RcIni_Path( path ) )
		return 0;

	MultiByteToWideChar( CP_ACP, 0, section, -1, wsection, RC_INI_TEXT );
	MultiByteToWideChar( CP_ACP, 0, key, -1, wkey, RC_INI_TEXT );
	if ( path[0] && MultiByteToWideChar( CP_ACP, 0, value, -1, wvalue, RC_INI_TEXT ) )
		WritePrivateProfileStringW( wsection, wkey, wvalue, path );
	return 1;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CRegistry::CRegistry( void )
{
	// Assume failure
	m_bValid	= false;
	m_hKey		= 0;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CRegistry::~CRegistry( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Read integer from registry
// Input  : *key -
//			defaultValue -
// Output : int
//-----------------------------------------------------------------------------
int CRegistry::ReadInt( const char *key, int defaultValue /*= 0*/ )
{
	LONG lResult;           // Registry function result code
	DWORD dwType;           // Type of key
	DWORD dwSize;           // Size of element data

	int value;

	if ( !m_bValid )
	{
		return defaultValue;
	}

	if ( !m_hKey )	// ReCoF: the ini file
	{
		char szValue[32];
		return RcIni_Read( GetGameName_guess(), key, szValue, sizeof( szValue ) ) > 0 ? atoi( szValue ) : defaultValue;
	}

	dwSize = sizeof( DWORD );

	lResult = RegQueryValueEx(
		m_hKey,		// handle to key
		key,	// value name
		0,			// reserved
		&dwType,    // type buffer
		(LPBYTE)&value,    // data buffer
		&dwSize );  // size of data buffer

	if (lResult != ERROR_SUCCESS)  // Failure
		return defaultValue;

	if (dwType != REG_DWORD)
		return defaultValue;

	return value;
}

//-----------------------------------------------------------------------------
// Purpose: Save integer to registry
// Input  : *key -
//			value -
//-----------------------------------------------------------------------------
void CRegistry::WriteInt( const char *key, int value )
{
	DWORD dwSize;           // Size of element data

	if ( !m_bValid )
	{
		return;
	}

	if ( !m_hKey )	// ReCoF: the ini file
	{
		char szValue[32];
		wsprintf( szValue, rc_szIniInt, value );
		RcIni_Write( GetGameName_guess(), key, szValue );
		return;
	}

	dwSize = sizeof( DWORD );

	RegSetValueEx(
		m_hKey,		// handle to key
		key,	// value name
		0,			// reserved
		REG_DWORD,		// type buffer
		(LPBYTE)&value,    // data buffer
		dwSize );  // size of data buffer
}

//-----------------------------------------------------------------------------
// Purpose: Read string value from registry
// Input  : *key -
//			*defaultValue -
// Output : const char
//-----------------------------------------------------------------------------
const char *CRegistry::ReadString( const char *key, const char *defaultValue /* = NULL */ )
{
	LONG lResult;
	// Type of key
	DWORD dwType;
	// Size of element data
	DWORD dwSize = 512;

	static char value[ 512 ];

	value[0] = 0;

	if ( !m_bValid )
	{
		return defaultValue;
	}

	if ( !m_hKey )	// ReCoF: the ini file
		return RcIni_Read( GetGameName_guess(), key, value, sizeof( value ) ) > 0 ? value : defaultValue;

	lResult = RegQueryValueEx(
		m_hKey,		// handle to key
		key,	// value name
		0,			// reserved
		&dwType,    // type buffer
		(unsigned char *)value,    // data buffer
		&dwSize );  // size of data buffer

	if ( lResult != ERROR_SUCCESS )
	{
		return defaultValue;
	}

	if ( dwType != REG_SZ )
	{
		return defaultValue;
	}

	return value;
}

//-----------------------------------------------------------------------------
// Purpose: Save string to registry
// Input  : *key -
//			*value -
//-----------------------------------------------------------------------------
void CRegistry::WriteString( const char *key, const char *value )
{
	DWORD dwSize;           // Size of element data

	if ( !m_bValid )
	{
		return;
	}

	if ( !m_hKey )	// ReCoF: the ini file
	{
		RcIni_Write( GetGameName_guess(), key, value );
		return;
	}

	dwSize = (DWORD)( strlen( value ) + 1 );

	RegSetValueEx(
		m_hKey,		// handle to key
		key,	// value name
		0,			// reserved
		REG_SZ,		// type buffer
		(LPBYTE)value,    // data buffer
		dwSize );  // size of data buffer
}

//-----------------------------------------------------------------------------
// Purpose: Name of the game key under Software\Valve
// Output : const char
//-----------------------------------------------------------------------------
static const char *GetGameName_guess( void )
{
	return "Cry of Fear";
}

//-----------------------------------------------------------------------------
// Purpose: Open default launcher key based on game directory
//-----------------------------------------------------------------------------
void CRegistry::Init( void )
{
	LONG lResult;           // Registry function result code
	ULONG dwDisposition;    // Type of key opening event

	// ReCoF: a valid object without a key keeps its values in the ini file
	wchar_t wszIni[RC_INI_PATH];
	if ( RcIni_Path( wszIni ) )
	{
		m_hKey = 0;
		m_bValid = true;
		return;
	}

	char szModelKey[ 1024 ];
	wsprintf( szModelKey, "Software\\Valve\\%s\\Settings\\", GetGameName_guess() );

	lResult = RegCreateKeyEx(
		HKEY_CURRENT_USER,	// handle of open key
		szModelKey,			// address of name of subkey to open
		0,					// DWORD ulOptions,	  // reserved
		NULL,				// Type of value
		REG_OPTION_NON_VOLATILE, // Store permanently in reg.
		KEY_ALL_ACCESS,		// REGSAM samDesired, // security access mask
		NULL,
		&m_hKey,			// Key we are creating
		&dwDisposition );	// Type of creation

	if ( lResult != ERROR_SUCCESS )
	{
		m_bValid = false;
		return;
	}

	// Success
	m_bValid = true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CRegistry::Shutdown( void )
{
	if ( !m_bValid )
		return;

	// Make invalid
	m_bValid = false;
	if ( m_hKey )
		RegCloseKey( m_hKey );
}

#pragma code_seg()
#pragma const_seg()
