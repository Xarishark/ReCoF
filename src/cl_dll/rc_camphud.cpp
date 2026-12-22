//-----------------------------------------------------------------------------
// ReCoF (B623): a campaign's own HUD. A campaign in its own folder (cryoffear/custom/<folder>/) can ship
// resource/rml/hud.rml, an RML page the client draws over the game while the campaign runs, in the HUD panel's own
// turn: under the subtitles, the hints and the in-game screens, which keep theirs. Its data model "hud" holds the
// client's own values, read for each picture, without the network: health, stamina, the weapon in hand with its clip
// and ammo, and more (docs/campaign-hud.md). <body hide="health stamina ammo crosshair"> hides those parts of Cry of
// Fear's HUD so that the page's take their place. The scripts' SetPageText, SetPageRml, SetPageClass and
// SetPageAttribute reach its elements too (rc_rml.cpp RcRml_PageElement), for what only the server knows.
// rc_camphud_reload reads the page again, for editing it with the game running.
//-----------------------------------------------------------------------------

// RmlUi first: the game's headers define macros (min, max and Windows' A and W names) its headers would trip on
#include <RmlUi/Core.h>

#include "hud.h"
#include "cl_util.h"
#include "vgui_TeamFortressViewport.h"
#include "HUDControl_guess.h"
#include "ammohistory.h"
#include "rc_camphud.h"

#include <string.h>

// rc_rml.cpp
bool RcRml_Ready( void );
void RcRml_RenderContext( Rml::Context *ctx );

static Rml::Context			*s_pRcCampHudCtx;
static Rml::ElementDocument	*s_pRcCampHudDoc;
static Rml::DataModelHandle	s_RcCampHudModel;
static char					s_szRcCampHudFolder[64];	// the campaign whose page was looked for, "" none
static int					s_iRcCampHudHide;			// RC_CAMPHUD_* the page hides
static bool					s_bRcCampHudReload;

static int RcCampHud_Health( void )
{
	int h = gHUD.m_Health.m_iHealth;
	return h < 0 ? 0 : h;
}

static WEAPON *RcCampHud_Weapon( void )
{
	return gHUD.m_Ammo.m_pWeapon;
}

// the letterbox's black bars are on (a cutscene); its panels stay, slid off the screen, when they are off
static bool RcCampHud_Cutscene( void )
{
	return gHUD.m_BlackBar_guess.m_iOn_guess != 0;
}

static void RcCampHud_Unload( void )
{
	if ( s_pRcCampHudDoc )
		s_pRcCampHudDoc->Close();
	s_pRcCampHudDoc = NULL;
	s_iRcCampHudHide = 0;
}

static bool RcCampHud_MakeContext( void )
{
	if ( s_pRcCampHudCtx )
		return true;
	s_pRcCampHudCtx = Rml::CreateContext( "rccamphud", Rml::Vector2i( ScreenWidth, ScreenHeight ) );
	if ( !s_pRcCampHudCtx )
		return false;

	Rml::DataModelConstructor model = s_pRcCampHudCtx->CreateDataModel( "hud" );
	if ( model )
	{
		model.BindFunc( "health", []( Rml::Variant &v ) { v = RcCampHud_Health(); } );
		model.BindFunc( "dead", []( Rml::Variant &v ) { v = RcCampHud_Health() <= 0; } );
		model.BindFunc( "stamina", []( Rml::Variant &v )
			{ v = gViewPort && gViewPort->m_pHUDControl_guess ? gViewPort->m_pHUDControl_guess->m_iStamina_guess : 100; } );
		model.BindFunc( "weapon", []( Rml::Variant &v )
			{ WEAPON *w = RcCampHud_Weapon(); v = Rml::String( w ? w->szName : "" ); } );
		model.BindFunc( "clip", []( Rml::Variant &v ) { WEAPON *w = RcCampHud_Weapon(); v = w ? w->iClip : -1; } );
		model.BindFunc( "ammo", []( Rml::Variant &v )
			{ WEAPON *w = RcCampHud_Weapon(); v = w && w->iAmmoType > 0 ? gWR.CountAmmo( w->iAmmoType ) : -1; } );
		model.BindFunc( "ammo_max", []( Rml::Variant &v ) { WEAPON *w = RcCampHud_Weapon(); v = w ? w->iMax1 : -1; } );
		model.BindFunc( "hud", []( Rml::Variant &v )
			{ v = gHUD.m_pCvarDraw && gHUD.m_pCvarDraw->value && !( gHUD.m_iHideHUDDisplay & ( HIDEHUD_ALL | HIDEHUD_HEALTH ) ); } );
		model.BindFunc( "cutscene", []( Rml::Variant &v ) { v = RcCampHud_Cutscene(); } );
		model.BindFunc( "map", []( Rml::Variant &v )
		{
			char name[64];
			const char *p = gEngfuncs.pfnGetLevelName();
			const char *s = p ? strrchr( p, '/' ) : NULL;
			strncpy( name, s ? s + 1 : ( p ? p : "" ), sizeof( name ) - 1 );
			name[sizeof( name ) - 1] = 0;
			if ( char *dot = strrchr( name, '.' ) )
				*dot = 0;
			v = Rml::String( name );
		} );
		model.BindFunc( "time", []( Rml::Variant &v ) { v = gEngfuncs.GetClientTime(); } );
		s_RcCampHudModel = model.GetModelHandle();
	}
	return true;
}

// the campaign that runs now, its page loaded or dropped when that changes
static void RcCampHud_Update( void )
{
	const char *pszFolder = gEngfuncs.pfnGetCvarString( "rc_campaign" );
	const char *pszLevel = gEngfuncs.pfnGetLevelName();
	if ( !pszFolder || !pszLevel || !pszLevel[0] )
		pszFolder = "";

	if ( !s_bRcCampHudReload && !strcmp( pszFolder, s_szRcCampHudFolder ) )
		return;
	s_bRcCampHudReload = false;
	strncpy( s_szRcCampHudFolder, pszFolder, sizeof( s_szRcCampHudFolder ) - 1 );
	s_szRcCampHudFolder[sizeof( s_szRcCampHudFolder ) - 1] = 0;
	RcCampHud_Unload();
	if ( !s_szRcCampHudFolder[0] )
		return;

	// only a campaign that has the page: RmlUi would print an error for every other one
	char path[160];
	_snprintf( path, sizeof( path ) - 1, "custom/%s/resource/rml/hud.rml", s_szRcCampHudFolder );
	path[sizeof( path ) - 1] = 0;
	int size = 0;
	byte *data = gEngfuncs.COM_LoadFile( path, 5, &size );
	if ( !data )
		return;
	gEngfuncs.COM_FreeFile( data );

	if ( !RcRml_Ready() || !RcCampHud_MakeContext() )
		return;
	s_pRcCampHudDoc = s_pRcCampHudCtx->LoadDocument( path );
	if ( !s_pRcCampHudDoc )
	{
		gEngfuncs.Con_Printf( "Campaign HUD: could not read %s\n", path );
		return;
	}
	s_pRcCampHudDoc->Show( Rml::ModalFlag::None, Rml::FocusFlag::None );

	// the parts of Cry of Fear's HUD the page takes the place of
	static const struct { const char *name; int bit; } parts[] =
	{
		{ "health", RC_CAMPHUD_HEALTH }, { "stamina", RC_CAMPHUD_STAMINA }, { "ammo", RC_CAMPHUD_AMMO },
		{ "crosshair", RC_CAMPHUD_CROSSHAIR },
	};
	Rml::String hide = s_pRcCampHudDoc->GetAttribute<Rml::String>( "hide", "" );
	for ( size_t i = 0; i < sizeof( parts ) / sizeof( parts[0] ); i++ )
	{
		size_t at = hide.find( parts[i].name );
		size_t len = strlen( parts[i].name );
		while ( at != Rml::String::npos )
		{
			bool start = at == 0 || hide[at - 1] == ' ' || hide[at - 1] == ',';
			bool end = at + len == hide.size() || hide[at + len] == ' ' || hide[at + len] == ',';
			if ( start && end )
			{
				s_iRcCampHudHide |= parts[i].bit;
				break;
			}
			at = hide.find( parts[i].name, at + 1 );
		}
	}
	gEngfuncs.Con_Printf( "Campaign HUD: %s%s%s\n", path, hide.empty() ? "" : ", hides ", hide.c_str() );
}

void RcCampHud_Paint( void )
{
	RcCampHud_Update();
	if ( !s_pRcCampHudDoc || !s_pRcCampHudCtx )
		return;

	const Rml::Vector2i size( ScreenWidth, ScreenHeight );
	if ( s_pRcCampHudCtx->GetDimensions() != size )
		s_pRcCampHudCtx->SetDimensions( size );
	s_pRcCampHudCtx->SetDensityIndependentPixelRatio( ScreenHeight / 1080.0f );	// 1dp is a pixel at 1080 lines
	if ( s_RcCampHudModel )
		s_RcCampHudModel.DirtyAllVariables();
	RcRml_RenderContext( s_pRcCampHudCtx );
}

bool RcCampHud_Hides( int part )
{
	return s_pRcCampHudDoc && ( s_iRcCampHudHide & part );
}

Rml::Element *RcCampHud_Element( const Rml::String &id )
{
	return s_pRcCampHudDoc ? s_pRcCampHudDoc->GetElementById( id ) : NULL;
}

static void RcCampHudReload_f( void )
{
	s_bRcCampHudReload = true;
	if ( s_pRcCampHudCtx )
	{
		// the style sheets and the page from disk again, not RmlUi's cache
		Rml::Factory::ClearStyleSheetCache();
		Rml::Factory::ClearTemplateCache();
	}
}

void RcCampHud_Init( void )
{
	gEngfuncs.pfnAddCommand( "rc_camphud_reload", RcCampHudReload_f );
}

void RcCampHud_Shutdown( void )
{
	s_pRcCampHudDoc = NULL;
	s_RcCampHudModel = Rml::DataModelHandle();
	if ( s_pRcCampHudCtx )
		Rml::RemoveContext( "rccamphud" );
	s_pRcCampHudCtx = NULL;
	s_szRcCampHudFolder[0] = 0;
	s_iRcCampHudHide = 0;
}
