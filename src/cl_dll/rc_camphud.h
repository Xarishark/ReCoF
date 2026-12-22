// ReCoF (B623): a campaign's own HUD page, resource/rml/hud.rml (rc_camphud.cpp)
#ifndef RC_CAMPHUD_H
#define RC_CAMPHUD_H

// the parts of Cry of Fear's HUD a page can hide: <body hide="health stamina ammo crosshair">
enum
{
	RC_CAMPHUD_HEALTH		= 1,	// the health bar
	RC_CAMPHUD_STAMINA		= 2,	// the stamina bar
	RC_CAMPHUD_AMMO			= 4,	// the ammo display, with the crosshair drawn with it
	RC_CAMPHUD_CROSSHAIR	= 8,	// the red crosshair
};

void RcCampHud_Init( void );		// rc_camphud_reload
void RcCampHud_Paint( void );		// CHUDControl::paint: the page, loaded or dropped as the campaign changes
bool RcCampHud_Hides( int part );	// a page shows and hides that part
void RcCampHud_Shutdown( void );	// before Rml::Shutdown

#endif
