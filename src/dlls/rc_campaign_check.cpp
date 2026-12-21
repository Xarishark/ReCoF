//-----------------------------------------------------------------------------
// ReCoF (B602): rc_campaign_check <folder>, for campaign makers: what a custom campaign in cryoffear/custom/<folder>/
// needs and what it changes, without playing it.
//   - its size and its files, by folder
//   - its .custom manifest and first map
//   - the files its maps name (models, sprites, sounds, music, pictures, the next maps, the WADs and the sky) that are
//     neither in the campaign nor in the game, with the maps that name them
//   - the game's files it replaces while it runs
//   - the files another installed campaign ships too (each campaign has its own folder, so they do not clash, but a
//     shared name often means a copied file)
// It reads the entity lump of each maps/*.bsp of the folder (BSP 30), so it sees what the map's entities name, not
// what the game's code loads for them (a monster's own model, the weapons).
//-----------------------------------------------------------------------------
#include <string>
#include <vector>
#include <set>
#include <map>
#include <algorithm>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#ifndef _WIN32
#include <dirent.h>
#include <sys/stat.h>
#endif

void RcSay( const char *fmt, ... );	// a line in the console (rc_script.cpp)

struct RcCheckFile
{
	std::string rel;	// lower case, with /
	long size;
};

static std::string RcCheckLow( std::string s )
{
	for ( size_t i = 0; i < s.length(); i++ )
	{
		s[i] = (char)tolower( (unsigned char)s[i] );
		if ( s[i] == '\\' )
			s[i] = '/';
	}
	return s;
}

static bool RcCheckFolderOk( const std::string &s )
{
	if ( s.empty() || s.length() > 63 || s[0] == '/' || s.find( ".." ) != std::string::npos )
		return false;
	for ( size_t i = 0; i < s.length(); i++ )
	{
		if ( (unsigned char)s[i] < ' ' || s[i] == '\\' || s[i] == ':' )
			return false;
	}
	return true;
}

// every file under root (with a / at its end), into out with its path from root
static void RcCheckWalk( const std::string &root, const std::string &rel, std::vector<RcCheckFile> &out, int depth = 0 )
{
	if ( depth > 12 || out.size() > 50000 )
		return;
#ifdef _WIN32
	WIN32_FIND_DATAA fd;
	HANDLE h = FindFirstFileA( ( root + rel + "*" ).c_str(), &fd );
	if ( h == INVALID_HANDLE_VALUE )
		return;
	do
	{
		std::string n = fd.cFileName;
		if ( n == "." || n == ".." )
			continue;
		if ( fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY )
			RcCheckWalk( root, rel + n + "/", out, depth + 1 );
		else
			out.push_back( { RcCheckLow( rel + n ), (long)fd.nFileSizeLow } );
	}
	while ( FindNextFileA( h, &fd ) );
	FindClose( h );
#else
	DIR *d = opendir( ( root + rel ).c_str() );
	if ( !d )
		return;
	while ( struct dirent *e = readdir( d ) )
	{
		std::string n = e->d_name;
		if ( n == "." || n == ".." )
			continue;
		struct stat st;
		if ( stat( ( root + rel + n ).c_str(), &st ) )
			continue;
		if ( S_ISDIR( st.st_mode ) )
			RcCheckWalk( root, rel + n + "/", out, depth + 1 );
		else
			out.push_back( { RcCheckLow( rel + n ), (long)st.st_size } );
	}
	closedir( d );
#endif
}

// the folders inside root
static void RcCheckFolders( const std::string &root, std::vector<std::string> &out )
{
#ifdef _WIN32
	WIN32_FIND_DATAA fd;
	HANDLE h = FindFirstFileA( ( root + "*" ).c_str(), &fd );
	if ( h == INVALID_HANDLE_VALUE )
		return;
	do
	{
		std::string n = fd.cFileName;
		if ( n != "." && n != ".." && ( fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ) )
			out.push_back( n );
	}
	while ( FindNextFileA( h, &fd ) );
	FindClose( h );
#else
	DIR *d = opendir( root.c_str() );
	if ( !d )
		return;
	while ( struct dirent *e = readdir( d ) )
	{
		std::string n = e->d_name;
		struct stat st;
		if ( n != "." && n != ".." && !stat( ( root + n ).c_str(), &st ) && S_ISDIR( st.st_mode ) )
			out.push_back( n );
	}
	closedir( d );
#endif
}

static bool RcCheckExists( const std::string &path )
{
	FILE *f = fopen( path.c_str(), "rb" );
	if ( f )
		fclose( f );
	return f != NULL;
}

static bool RcCheckRead( const std::string &path, std::string &out )
{
	FILE *f = fopen( path.c_str(), "rb" );
	if ( !f )
		return false;
	fseek( f, 0, SEEK_END );
	long len = ftell( f );
	fseek( f, 0, SEEK_SET );
	if ( len < 0 || len > 256 * 1024 * 1024 )
	{
		fclose( f );
		return false;
	}
	out.resize( len );
	bool ok = !len || fread( &out[0], 1, len, f ) == (size_t)len;
	fclose( f );
	return ok;
}

// the entities of a BSP 30 map, each a list of key and value pairs; false if it is not one
typedef std::vector<std::pair<std::string, std::string> > RcCheckEnt;

static bool RcCheckEntities( const std::string &bsp, std::vector<RcCheckEnt> &out )
{
	if ( bsp.size() < 4 + 15 * 8 )
		return false;
	const int *head = (const int *)bsp.data();
	if ( head[0] != 30 )
		return false;
	// lump 0 holds the entities; a few tools swap lumps 0 and 1
	for ( int lump = 0; lump < 2; lump++ )
	{
		int ofs = head[1 + lump * 2], len = head[2 + lump * 2];
		if ( ofs < 0 || len <= 0 || (size_t)ofs + len > bsp.size() )
			continue;
		const char *p = bsp.data() + ofs, *end = p + len;
		while ( p < end && isspace( (unsigned char)*p ) )
			p++;
		if ( p >= end || *p != '{' )
			continue;
		RcCheckEnt ent;
		std::string key;
		bool inEnt = false, haveKey = false;
		while ( p < end && *p )
		{
			if ( *p == '{' )
			{
				ent.clear();
				inEnt = true;
				haveKey = false;
				p++;
			}
			else if ( *p == '}' )
			{
				if ( inEnt )
					out.push_back( ent );
				inEnt = false;
				p++;
			}
			else if ( *p == '"' )
			{
				const char *q = ++p;
				while ( p < end && *p != '"' )
					p++;
				std::string s( q, p - q );
				if ( p < end )
					p++;
				if ( !haveKey )
					key = s;
				else
					ent.push_back( std::make_pair( RcCheckLow( key ), s ) );
				haveKey = !haveKey;
			}
			else
				p++;
		}
		return true;
	}
	return false;
}

// the quoted values of a .custom manifest's key
static std::string RcCheckManifestValue( const std::string &text, const char *pszKey )
{
	std::vector<std::string> tokens;
	for ( size_t i = 0; i < text.size(); )
	{
		if ( text[i] == '"' )
		{
			size_t j = text.find( '"', i + 1 );
			if ( j == std::string::npos )
				break;
			tokens.push_back( text.substr( i + 1, j - i - 1 ) );
			i = j + 1;
		}
		else if ( !isspace( (unsigned char)text[i] ) )
		{
			size_t j = i;
			while ( j < text.size() && !isspace( (unsigned char)text[j] ) && text[j] != '"' )
				j++;
			tokens.push_back( text.substr( i, j - i ) );
			i = j;
		}
		else
			i++;
	}
	for ( size_t i = 0; i + 1 < tokens.size(); i++ )
	{
		if ( !stricmp( tokens[i].c_str(), pszKey ) )
			return tokens[i + 1];
	}
	return "";
}

// up to 60 lines of a list, then how many more
static void RcCheckList( const std::vector<std::string> &lines )
{
	for ( size_t i = 0; i < lines.size() && i < 60; i++ )
		RcSay( "  %s", lines[i].c_str() );
	if ( lines.size() > 60 )
		RcSay( "  ... and %d more", (int)lines.size() - 60 );
}

void RcCampaignCheck( const std::string &folder )
{
	char szGame[256];
	GET_GAME_DIR( szGame );
	const std::string game = std::string( szGame ) + "/", custom = game + "custom/", root = custom + folder + "/";

	std::vector<RcCheckFile> files;
	RcCheckWalk( root, "", files );
	if ( files.empty() )
	{
		RcSay( "rc_campaign_check: custom/%s has no files (a campaign goes in cryoffear/custom/<folder>/, laid out like cryoffear/)", folder.c_str() );
		return;
	}

	// the size, by top folder
	std::map<std::string, std::pair<int, double> > parts;
	double total = 0;
	std::set<std::string> own;
	for ( size_t i = 0; i < files.size(); i++ )
	{
		size_t slash = files[i].rel.find( '/' );
		std::string top = slash == std::string::npos ? "(top)" : files[i].rel.substr( 0, slash );
		parts[top].first++;
		parts[top].second += files[i].size;
		total += files[i].size;
		own.insert( files[i].rel );
	}
	RcSay( "rc_campaign_check: custom/%s, %d files, %.1f MB", folder.c_str(), (int)files.size(), total / 1048576.0 );
	std::string line;
	for ( std::map<std::string, std::pair<int, double> >::iterator it = parts.begin(); it != parts.end(); ++it )
	{
		char sz[128];
		_snprintf( sz, sizeof( sz ) - 1, "%s%s %d (%.1f MB)", line.empty() ? "" : ", ", it->first.c_str(), it->second.first, it->second.second / 1048576.0 );
		sz[sizeof( sz ) - 1] = 0;
		line += sz;
	}
	RcSay( "  %s", line.c_str() );

	// where a needed file can come from: the campaign, then the game
	const std::string roots[3] = { root, game, "valve/" };
	auto found = [&]( const std::string &rel ) -> bool
	{
		if ( own.count( rel ) )
			return true;
		for ( int r = 1; r < 3; r++ )
		{
			if ( RcCheckExists( roots[r] + rel ) )
				return true;
		}
		return false;
	};

	// the manifest
	std::vector<std::string> maps, manifests;
	for ( size_t i = 0; i < files.size(); i++ )
	{
		const std::string &r = files[i].rel;
		if ( r.compare( 0, 5, "maps/" ) || r.find( '/', 5 ) != std::string::npos )
			continue;
		if ( r.size() > 4 && !r.compare( r.size() - 4, 4, ".bsp" ) )
			maps.push_back( r.substr( 5, r.size() - 9 ) );
		else if ( r.size() > 7 && !r.compare( r.size() - 7, 7, ".custom" ) )
			manifests.push_back( r );
	}
	if ( manifests.empty() )
		RcSay( "Manifest: no maps/*.custom, so the campaign is not in the Custom Campaign list" );
	for ( size_t i = 0; i < manifests.size(); i++ )
	{
		std::string text;
		RcCheckRead( root + manifests[i], text );
		std::string first = RcCheckLow( RcCheckManifestValue( text, "firstmap" ) ), title = RcCheckManifestValue( text, "description" );
		RcSay( "Manifest: %s, \"%s\" by %s, first map %s%s", manifests[i].c_str(), title.c_str(),
			RcCheckManifestValue( text, "author" ).c_str(), first.empty() ? "(none)" : first.c_str(),
			first.empty() ? ": the campaign cannot start" : found( "maps/" + first + ".bsp" ) ? "" : ": MISSING" );
	}

	// what the maps name
	std::map<std::string, std::set<std::string> > need;	// file, the maps that name it
	int nNotBsp = 0;
	// ReCoF (B609): the level changes between the campaign's maps, and each map's landmarks and ways out
	struct RcCheckChange { std::string from, to, landmark; };
	std::vector<RcCheckChange> changes;
	std::map<std::string, std::set<std::string> > landmarks;
	std::set<std::string> links;	// "from to landmark"
	for ( size_t m = 0; m < maps.size(); m++ )
	{
		std::string bsp;
		std::vector<RcCheckEnt> ents;
		if ( !RcCheckRead( root + "maps/" + maps[m] + ".bsp", bsp ) || !RcCheckEntities( bsp, ents ) )
		{
			nNotBsp++;
			RcSay( "maps/%s.bsp: not a BSP 30 map (or its entities cannot be read)", maps[m].c_str() );
			continue;
		}
		for ( size_t e = 0; e < ents.size(); e++ )
		{
			std::string cls;
			std::string next, landmark, name;
			for ( size_t k = 0; k < ents[e].size(); k++ )
			{
				if ( ents[e][k].first == "classname" )
					cls = RcCheckLow( ents[e][k].second );
				else if ( ents[e][k].first == "map" )
					next = RcCheckLow( ents[e][k].second );
				else if ( ents[e][k].first == "landmark" )
					landmark = RcCheckLow( ents[e][k].second );
				else if ( ents[e][k].first == "targetname" )
					name = RcCheckLow( ents[e][k].second );
			}
			if ( cls == "info_landmark" && !name.empty() )
				landmarks[RcCheckLow( maps[m] )].insert( name );
			else if ( cls == "trigger_changelevel" && !next.empty() )
			{
				RcCheckChange c = { RcCheckLow( maps[m] ), next, landmark };
				changes.push_back( c );
				links.insert( c.from + " " + c.to + " " + c.landmark );
			}
			for ( size_t k = 0; k < ents[e].size(); k++ )
			{
				const std::string &key = ents[e][k].first;
				std::string v = RcCheckLow( ents[e][k].second );
				while ( !v.empty() && ( v[0] == '/' || v[0] == '*' || v[0] == ' ' ) )
					v.erase( 0, 1 );
				if ( v.empty() )
					continue;
				if ( cls == "trigger_changelevel" && key == "map" )
					need["maps/" + v + ".bsp"].insert( maps[m] );
				else if ( cls == "worldspawn" && key == "wad" )
				{
					// each WAD by its name, as the engine looks for it in the game's folders
					for ( size_t a = 0; a < v.size(); )
					{
						size_t b = v.find( ';', a );
						std::string w = v.substr( a, b == std::string::npos ? std::string::npos : b - a );
						size_t s = w.rfind( '/' );
						if ( s != std::string::npos )
							w.erase( 0, s + 1 );
						if ( !w.empty() )
							need[w].insert( maps[m] );
						if ( b == std::string::npos )
							break;
						a = b + 1;
					}
				}
				else if ( cls == "worldspawn" && key == "skyname" )
				{
					static const char *faces[6] = { "up", "dn", "lf", "rt", "ft", "bk" };
					for ( int f = 0; f < 6; f++ )
						need["gfx/env/" + v + faces[f] + ".tga"].insert( maps[m] );
				}
				else if ( v.size() > 4 )
				{
					std::string ext = v.substr( v.size() - 4 );
					if ( ext == ".mdl" || ext == ".spr" || ( ext == ".tga" && v.find( '/' ) != std::string::npos ) )
						need[v].insert( maps[m] );
					else if ( ext == ".wav" )
						need["sound/" + v].insert( maps[m] );
					else if ( ext == ".mp3" && !found( v ) )
						need["sound/" + v].insert( maps[m] );	// music: its own path or under sound/
				}
			}
		}
	}
	std::vector<std::string> missing;
	for ( std::map<std::string, std::set<std::string> >::iterator it = need.begin(); it != need.end(); ++it )
	{
		if ( found( it->first ) )
			continue;
		std::string by;
		int n = 0;
		for ( std::set<std::string>::iterator s = it->second.begin(); s != it->second.end() && n < 4; ++s, n++ )
			by += ( n ? ", " : "" ) + *s;
		if ( it->second.size() > 4 )
			by += ", ...";
		missing.push_back( it->first + "  (" + by + ")" );
	}
	RcSay( "Missing: %d of the %d files the maps name are neither in the campaign nor in the game", (int)missing.size(), (int)need.size() );
	RcCheckList( missing );

	// ReCoF (B609): a level change brings the player over only when the next map has a trigger_changelevel back with
	// the same landmark (the engine restores the player from the maps the new map links to); without it the game
	// crashes as the next map starts. A landmark missing in either map breaks the change too.
	std::set<std::string> own_maps;
	for ( size_t m = 0; m < maps.size(); m++ )
		own_maps.insert( RcCheckLow( maps[m] ) );
	std::vector<std::string> bad_changes;
	std::set<std::string> seen;
	for ( size_t i = 0; i < changes.size(); i++ )
	{
		const RcCheckChange &c = changes[i];
		if ( !own_maps.count( c.to ) || !seen.insert( c.from + " " + c.to + " " + c.landmark ).second )
			continue;	// a map of the game, or the same change twice
		std::string what = c.from + " to " + c.to + " (landmark " + ( c.landmark.empty() ? "none" : c.landmark ) + "): ";
		if ( c.landmark.empty() )
			bad_changes.push_back( what + "no landmark, so the player is not carried over" );
		else if ( !landmarks[c.from].count( c.landmark ) )
			bad_changes.push_back( what + "no info_landmark of that name in " + c.from + ", so the change is left out" );
		else if ( !landmarks[c.to].count( c.landmark ) )
			bad_changes.push_back( what + "no info_landmark of that name in " + c.to );
		else if ( !links.count( c.to + " " + c.from + " " + c.landmark ) )
			bad_changes.push_back( what + c.to + " has no trigger_changelevel back to " + c.from + " with this landmark, so the game crashes as it starts (one that is use only, spawnflags 2, is enough)" );
	}
	RcSay( "Level changes: %d between the campaign's maps, %d with a problem", (int)seen.size(), (int)bad_changes.size() );
	RcCheckList( bad_changes );

	// the game's files it replaces
	std::vector<std::string> replaced;
	for ( size_t i = 0; i < files.size(); i++ )
	{
		if ( RcCheckExists( game + files[i].rel ) || RcCheckExists( "valve/" + files[i].rel ) )
			replaced.push_back( files[i].rel );
	}
	RcSay( "Replaces: %d of the game's files while the campaign runs", (int)replaced.size() );
	RcCheckList( replaced );

	// files other campaigns ship too
	std::vector<std::string> others, shared;
	RcCheckFolders( custom, others );
	std::sort( others.begin(), others.end() );
	for ( size_t o = 0; o < others.size(); o++ )
	{
		if ( !stricmp( others[o].c_str(), folder.c_str() ) )
			continue;
		std::vector<RcCheckFile> theirs;
		RcCheckWalk( custom + others[o] + "/", "", theirs );
		for ( size_t i = 0; i < theirs.size(); i++ )
		{
			if ( own.count( theirs[i].rel ) )
				shared.push_back( theirs[i].rel + "  (custom/" + others[o] + ")" );
		}
	}
	RcSay( "Shared: %d files of another installed campaign have the same name", (int)shared.size() );
	RcCheckList( shared );

	bool scripts = false;
	for ( size_t i = 0; i < files.size() && !scripts; i++ )
		scripts = !files[i].rel.compare( 0, 8, "scripts/" );
	if ( scripts )
		RcSay( "The campaign has scripts: rc_script_check %s compiles them", folder.c_str() );
	RcSay( "rc_campaign_check: %d missing, %d level change problems, %d replaced, %d shared%s", (int)missing.size(), (int)bad_changes.size(),
		(int)replaced.size(), (int)shared.size(), nNotBsp ? ", some maps could not be read" : "" );
}

// rc_campaign_check <folder>, the running campaign without one
static void RcCampaignCheck_f( void )
{
	std::string folder = CMD_ARGC() > 1 ? CMD_ARGV( 1 ) : CVAR_GET_STRING( "rc_campaign" );
	if ( !RcCheckFolderOk( folder ) )
	{
		RcSay( "usage: rc_campaign_check <folder in cryoffear/custom>" );
		return;
	}
	RcCampaignCheck( folder );
}

void RcCampaignCheck_Init( void )
{
	g_engfuncs.pfnAddServerCommand( "rc_campaign_check", RcCampaignCheck_f );
}
