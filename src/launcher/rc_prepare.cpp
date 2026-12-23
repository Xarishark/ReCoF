// ReCoF: cof.exe --prepare --game=<Cry of Fear folder>, the setup step of RecompLauncher
// (recomplauncher.json). A ReCoF release has the layout of the game folder, so the step fills the folder of
// this cof.exe with the files of the player's own Cry of Fear 1.6a and leaves every file that is already there
// alone: ReCoF's own files, and the settings of a player who runs the step again. Every run with a usable folder
// fills in what is missing. A game that was set up before does not need the folder any more: when it is gone or not
// the right one, the step still ends well. The player's folder is only read. It opens no window: it prints
// "progress <0-1> <text>" lines, and "wrong-input game <reason>" for a folder it cannot use. Nothing here runs
// without --prepare.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "rc_prepare.h"

#define RC_PATH		1024

// The sizes of the 1.6a files (Steam build 5821301)
#define RC_HW_SIZE	2121828
#define RC_HL_SIZE	2413568

// Written last, in the data folder: every file of the game is in place
static const WCHAR rc_wszMark[] = L"setup\\cry-of-fear-1.6a.txt";

// What the player's folder has that is not part of the game: old saves, logs, crash reports and the state of
// the launchers
static const WCHAR *const rc_rgpwszSkip[] =
{
	L"SAVE", L"cryoffear\\SAVE", L"cryoffear\\perflogs", L"crashes", L"qconsole.log", L".recof", L"recompdata", L"recof-setup.tmp"
};

// Files and folders ReCoF does not ship and cannot start without
static const WCHAR *const rc_rgpwszNeeded[] =
{
	L"filesystem_stdio.dll", L"vgui.dll", L"cryoffear\\maps"
};

struct RcCopy
{
	WCHAR		wszFrom[RC_PATH];
	WCHAR		wszTo[RC_PATH];
	WCHAR		wszTemp[RC_PATH];
	bool		bCopy;			// false: only add up what is missing
	int			nMissing;		// files to copy
	__int64		nTotal;			// and their bytes
	__int64		nDone;
	int			nPercent;
};

static void RcPrint( const char *pszText )
{
	DWORD dwWritten;
	WriteFile( GetStdHandle( STD_OUTPUT_HANDLE ), pszText, strlen( pszText ), &dwWritten, NULL );
}

static int RcWrongFolder( const char *pszReason )
{
	RcPrint( "wrong-input game " );
	RcPrint( pszReason );
	RcPrint( "\n" );
	return 1;
}

// dir\name; false when it does not fit
static bool RcJoin( WCHAR *pwszOut, const WCHAR *pwszDir, const WCHAR *pwszName )
{
	if ( wcslen( pwszDir ) + wcslen( pwszName ) + 2 > RC_PATH )
		return false;

	wcscpy( pwszOut, pwszDir );
	if ( pwszDir[0] && pwszName[0] )
		wcscat( pwszOut, L"\\" );
	wcscat( pwszOut, pwszName );
	return true;
}

static bool RcExists( const WCHAR *pwszDir, const WCHAR *pwszName )
{
	WCHAR wszPath[RC_PATH];
	return RcJoin( wszPath, pwszDir, pwszName ) && GetFileAttributesW( wszPath ) != 0xFFFFFFFF;
}

static bool RcHasGame( const WCHAR *pwszDir )
{
	for ( int i = 0; i < sizeof( rc_rgpwszNeeded ) / sizeof( rc_rgpwszNeeded[0] ); i++ )
	{
		if ( !RcExists( pwszDir, rc_rgpwszNeeded[i] ) )
			return false;
	}
	return true;
}

static bool RcHasSize( const WCHAR *pwszDir, const WCHAR *pwszName, DWORD dwSize )
{
	WCHAR wszPath[RC_PATH];
	WIN32_FIND_DATAW find;

	if ( !RcJoin( wszPath, pwszDir, pwszName ) )
		return false;

	HANDLE hFind = FindFirstFileW( wszPath, &find );
	if ( hFind == INVALID_HANDLE_VALUE )
		return false;

	FindClose( hFind );
	return !find.nFileSizeHigh && find.nFileSizeLow == dwSize;
}

// true when the folder pwszInner is pwszOuter or lies in it
static bool RcInside( const WCHAR *pwszInner, const WCHAR *pwszOuter )
{
	size_t len = wcslen( pwszOuter );
	return !_wcsnicmp( pwszInner, pwszOuter, len ) && ( !pwszInner[len] || pwszInner[len] == L'\\' );
}

// --game=<folder> of the command line as a full path without a trailing slash; false without one
static bool RcGameArg( WCHAR *pwszOut )
{
	WCHAR wszArg[RC_PATH], *pwszFile;
	const WCHAR *pwsz = wcsstr( GetCommandLineW(), L"--game=" );
	int len = 0;

	if ( !pwsz )
		return false;

	// quoted as a whole ("--game=C:\Some folder"), only the folder quoted, or not at all
	WCHAR wchEnd = pwsz[-1] == L'"' ? L'"' : L' ';
	pwsz += 7;
	if ( *pwsz == L'"' )
	{
		wchEnd = L'"';
		pwsz++;
	}

	while ( *pwsz && *pwsz != wchEnd && len < RC_PATH - 1 )
		wszArg[len++] = *pwsz++;
	wszArg[len] = 0;

	if ( !len )
		return false;

	DWORD dwLen = GetFullPathNameW( wszArg, RC_PATH, pwszOut, &pwszFile );
	if ( !dwLen || dwLen >= RC_PATH )
		return false;

	while ( dwLen && pwszOut[dwLen - 1] == L'\\' )
		pwszOut[--dwLen] = 0;
	return true;
}

static int RcCopyFailed( const WCHAR *pwszRel, DWORD dwError )
{
	char szFile[RC_PATH * 3], szText[RC_PATH * 3 + 128];

	if ( !WideCharToMultiByte( CP_UTF8, 0, pwszRel, -1, szFile, sizeof( szFile ), NULL, NULL ) )
		strcpy( szFile, "a file" );

	sprintf( szText, "Could not write %s (Windows error %lu). Set the game up again to go on from there.\n", szFile, dwError );
	RcPrint( szText );
	return 1;
}

// The folder pwszRel of the player's copy: adds up the files the game does not have yet, or copies them. Each
// one is copied under another name first, so a run that is stopped never leaves half a file in its place
static int RcCopyFolder( RcCopy *pCopy, const WCHAR *pwszRel )
{
	WCHAR wszDir[RC_PATH], wszPath[RC_PATH], wszRel[RC_PATH], wszTarget[RC_PATH];
	WIN32_FIND_DATAW find;
	int nResult = 0;

	if ( !RcJoin( wszDir, pCopy->wszFrom, pwszRel ) || !RcJoin( wszPath, wszDir, L"*" ) )
		return RcCopyFailed( pwszRel, ERROR_FILENAME_EXCED_RANGE );

	HANDLE hFind = FindFirstFileW( wszPath, &find );
	if ( hFind == INVALID_HANDLE_VALUE )
		return RcCopyFailed( pwszRel, GetLastError() );

	do
	{
		if ( !wcscmp( find.cFileName, L"." ) || !wcscmp( find.cFileName, L".." ) )
			continue;

		if ( !RcJoin( wszRel, pwszRel, find.cFileName ) || !RcJoin( wszPath, pCopy->wszFrom, wszRel ) || !RcJoin( wszTarget, pCopy->wszTo, wszRel ) )
		{
			nResult = RcCopyFailed( find.cFileName, ERROR_FILENAME_EXCED_RANGE );
			break;
		}

		bool bSkip = false;
		for ( int i = 0; i < sizeof( rc_rgpwszSkip ) / sizeof( rc_rgpwszSkip[0] ); i++ )
		{
			if ( !_wcsicmp( wszRel, rc_rgpwszSkip[i] ) )
				bSkip = true;
		}
		if ( bSkip )
			continue;

		if ( find.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY )
		{
			if ( pCopy->bCopy && !CreateDirectoryW( wszTarget, NULL ) && GetLastError() != ERROR_ALREADY_EXISTS )
				nResult = RcCopyFailed( wszRel, GetLastError() );
			else
				nResult = RcCopyFolder( pCopy, wszRel );
			continue;
		}

		if ( GetFileAttributesW( wszTarget ) != 0xFFFFFFFF )
			continue;

		__int64 nSize = ( (__int64)find.nFileSizeHigh << 32 ) | find.nFileSizeLow;
		if ( !pCopy->bCopy )
		{
			pCopy->nMissing++;
			pCopy->nTotal += nSize;
			continue;
		}

		if ( !CopyFileW( wszPath, pCopy->wszTemp, FALSE ) || !SetFileAttributesW( pCopy->wszTemp, FILE_ATTRIBUTE_NORMAL ) ||
			!MoveFileW( pCopy->wszTemp, wszTarget ) )
		{
			nResult = RcCopyFailed( wszRel, GetLastError() );
			continue;
		}

		pCopy->nDone += nSize;
		int nPercent = pCopy->nTotal ? (int)( pCopy->nDone * 99 / pCopy->nTotal ) : 99;
		if ( nPercent != pCopy->nPercent )
		{
			char szText[64];
			pCopy->nPercent = nPercent;
			sprintf( szText, "progress 0.%02d Copying Cry of Fear\n", nPercent );
			RcPrint( szText );
		}
	} while ( !nResult && FindNextFileW( hFind, &find ) );

	FindClose( hFind );
	return nResult;
}

// Why the player's folder cannot be used, NULL when it can
static const char *RcFolderProblem( const RcCopy *pCopy )
{
	if ( RcInside( pCopy->wszFrom, pCopy->wszTo ) || RcInside( pCopy->wszTo, pCopy->wszFrom ) )
		return "This is ReCoF's own folder. Choose the folder Steam installed Cry of Fear in.";

	if ( !RcExists( pCopy->wszFrom, L"cof.exe" ) || !RcHasGame( pCopy->wszFrom ) )
		return "This is not the Cry of Fear folder. Choose the one with cof.exe and the cryoffear folder in it (in Steam: Manage, Browse local files).";

	// 1.6a, or a 1.6a with ReCoF already in it, whose hw.dll and hl.dll are ReCoF's
	if ( !RcHasSize( pCopy->wszFrom, L"hw.dll", RC_HW_SIZE ) && !RcHasSize( pCopy->wszFrom, L"cryoffear\\cl_dlls\\hl.dll", RC_HL_SIZE ) &&
		!RcExists( pCopy->wszFrom, L"recof-cvars.json" ) )
		return "This is not Cry of Fear 1.6a, the version ReCoF needs. Let Steam update Cry of Fear, then choose its folder.";

	return NULL;
}

bool RcPrepare_Wanted( const char *lpCmdLine )
{
	return !strncmp( lpCmdLine, "--prepare", 9 ) && ( !lpCmdLine[9] || lpCmdLine[9] == ' ' );
}

int RcPrepare_Run( void )
{
	WCHAR wszData[RC_PATH], wszMark[RC_PATH], *pwszSlash;
	RcCopy copy;

	memset( &copy, 0, sizeof( copy ) );

	// The folder of this cof.exe is the game; the mark goes in the launcher's data folder
	DWORD dwLen = GetModuleFileNameW( NULL, copy.wszTo, RC_PATH );
	pwszSlash = dwLen && dwLen < RC_PATH ? wcsrchr( copy.wszTo, L'\\' ) : NULL;
	if ( pwszSlash )
		*pwszSlash = 0;

	dwLen = GetEnvironmentVariableW( L"RECOMPLAUNCHER_DATA", wszData, RC_PATH );
	if ( !pwszSlash || dwLen >= RC_PATH || ( !dwLen && !RcJoin( wszData, copy.wszTo, L"recompdata" ) ) ||
		!RcJoin( wszMark, wszData, rc_wszMark ) || !RcJoin( copy.wszTemp, copy.wszTo, L"recof-setup.tmp" ) )
	{
		RcPrint( "The path of the game's folder is too long.\n" );
		return 1;
	}

	bool bFolder = RcGameArg( copy.wszFrom );
	const char *pszProblem = bFolder ? RcFolderProblem( &copy ) : NULL;
	if ( !bFolder || pszProblem )
	{
		// An update of a game that is set up never fails on a folder it does not need any more
		if ( GetFileAttributesW( wszMark ) != 0xFFFFFFFF && RcHasGame( copy.wszTo ) )
		{
			RcPrint( "progress 1 Already built\n" );
			return 0;
		}

		if ( pszProblem )
			return RcWrongFolder( pszProblem );

		RcPrint( "Choose your Cry of Fear folder, the one with cof.exe in it.\n" );
		return 1;
	}

	// What a stopped run left
	SetFileAttributesW( copy.wszTemp, FILE_ATTRIBUTE_NORMAL );
	DeleteFileW( copy.wszTemp );

	RcPrint( "progress 0 Looking at your copy of Cry of Fear\n" );
	int nResult = RcCopyFolder( &copy, L"" );
	if ( nResult )
		return nResult;

	ULARGE_INTEGER nFree, nSize;
	if ( GetDiskFreeSpaceExW( copy.wszTo, &nFree, &nSize, NULL ) && (__int64)nFree.QuadPart < copy.nTotal )
	{
		char szText[160];
		const __int64 nMB = 1024 * 1024;
		sprintf( szText, "Not enough free space for the copy of Cry of Fear: it needs %d MB, and the drive has %d MB free.\n",
			(int)( ( copy.nTotal + nMB - 1 ) / nMB ), (int)( (__int64)nFree.QuadPart / nMB ) );
		RcPrint( szText );
		return 1;
	}

	if ( copy.nMissing )
	{
		copy.bCopy = true;
		nResult = RcCopyFolder( &copy, L"" );
		if ( nResult )
			return nResult;
	}

	// The mark, last; its folders are made one by one, those that exist stay
	for ( pwszSlash = wcschr( wszMark, L'\\' ); pwszSlash; pwszSlash = wcschr( pwszSlash + 1, L'\\' ) )
	{
		*pwszSlash = 0;
		CreateDirectoryW( wszMark, NULL );
		*pwszSlash = L'\\';
	}
	HANDLE hMark = CreateFileW( wszMark, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL );
	if ( hMark == INVALID_HANDLE_VALUE )
		return RcCopyFailed( rc_wszMark, GetLastError() );
	CloseHandle( hMark );

	RcPrint( "progress 1 Cry of Fear is ready\n" );
	return 0;
}
