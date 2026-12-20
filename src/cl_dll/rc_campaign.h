// ReCoF custom campaigns, client part (rc_campaign.cpp, B575): which campaign the next game and the running game
// belong to, their save names, and the campaign folder's copy of a file the game reads from disk

#ifndef RC_CAMPAIGN_H
#define RC_CAMPAIGN_H

#define RC_CAMPAIGN_FOLDER	64	// a folder inside cryoffear/custom/, with "/cryoffear" when the zip had that folder
#define RC_CAMPAIGN_KEY	32	// the name its saves carry: [a-z0-9_], empty for the main game

// the save name of a campaign: lower case, every character but a letter or a digit as '_'
void RcCampaign_MakeKey( const char *pszFrom, char *pszKey );

// the next new game or load is for this campaign (folder empty for one in maps/; both empty for the main game)
void RcCampaign_Pick( const char *pszFolder, const char *pszKey );

// the next one is for the campaign that runs now (a save point, the game over screen)
void RcCampaign_PickRunning( void );

// a new game or a load of the picked campaign starts now: rc_campaign names its folder (hw.dll mounts it at the map)
void RcCampaign_Apply( void );

// the picked campaign's save name and save info file of a slot: "cofsave1", "saveinfo1.cof" for the main game,
// "<key>_cofsave1", "<key>_saveinfo1.cof" for a campaign
const char *RcCampaign_Key( void );
void RcCampaign_SaveName( int slot, char *pszOut, int len );
void RcCampaign_InfoName( int slot, char *pszOut, int len );

// how many of a campaign's five slots hold a save
int RcCampaign_SaveCount( const char *pszKey );

// pszPath is <game folder>/<file> built for a read straight from disk: while a campaign folder is in the search path
// and has that file, pszPath becomes its copy (the game's own text files: notes, music, subtitles)
void RcCampaign_FilePath( char *pszPath, int len );

// ReCoF (B605): while a campaign's own menu shows (rc_rml.cpp), its folder is the one RcCampaign_FilePath looks in, so
// the menu's music and sounds are the campaign's, without changing rc_campaign; empty when no campaign menu shows
void RcCampaign_SetMenuFolder( const char *pszFolder );

#endif
