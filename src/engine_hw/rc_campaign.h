// ReCoF custom campaigns, engine part (rc_campaign.c): the campaign's folder in the search path

#ifndef RC_CAMPAIGN_H
#define RC_CAMPAIGN_H

void RcCampaign_AddPath( const char *pGameDir );	// FileSystem_SetGameDirectory: custom/<rc_campaign> before the game folder
void RcCampaign_Check( void );	// Host_Map_f and Host_Load: rc_campaign changed, the search path again

#endif
