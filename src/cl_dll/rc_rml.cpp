//-----------------------------------------------------------------------------
// ReCoF (B600): an RmlUi trial. RmlUi (MIT, src/external/RmlUi) lays out pages written in RML and RCSS (HTML and
// CSS for game interfaces) and draws them with rc_rml_render.cpp on the game's OpenGL context, inside a VGUI1 panel
// that covers the screen, so it sits over the game and the picture menu like the other VGUI1 screens and gets the
// mouse from VGUI1 and the keyboard from HUD_Key_Event. Text goes through FreeType (src/external/freetype) with the
// Inter faces the menus use. Nothing runs until a page is opened:
//   rml_open <page>	opens an RML page from the game's files (resource/rml/...), in place of the open one
//   rml_demo			opens resource/rml/demo.rml
//   rml_close			closes it
//   rml_reload			reads the open page and its style sheets again (to edit a page with the game running)
//   rml_debug			RmlUi's debugger over the page (the element tree, styles, the log)
// A page runs game commands from its event attributes, onclick="rml_close" or onchange="exec x.cfg", and the data
// model "cvars" shows and sets console variables: <input type="range" data-value="sensitivity"/>
//-----------------------------------------------------------------------------

// RmlUi first: the game's headers define macros (min, max and Windows' A and W names) its headers would trip on
#include <RmlUi/Core.h>
#include <RmlUi/Debugger.h>
#include "rc_rml_render.h"

#include "hud.h"
#include "cl_util.h"
#include "vgui_TeamFortressViewport.h"
#include "keydefs.h"

#include <string.h>

#define RC_RML_DEMO		"resource/rml/demo.rml"
#define RC_RML_FONTS	"resource/rml/fonts/"

//-----------------------------------------------------------------------------
// the engine's side of RmlUi: time, the console log, the clipboard and the game's file system
//-----------------------------------------------------------------------------
class CRcRmlSystem : public Rml::SystemInterface
{
public:
	double GetElapsedTime() override
	{
		LARGE_INTEGER now, freq;
		QueryPerformanceCounter( &now );
		QueryPerformanceFrequency( &freq );
		if ( !m_llStart )
			m_llStart = now.QuadPart;
		return (double)( now.QuadPart - m_llStart ) / (double)freq.QuadPart;
	}

	bool LogMessage( Rml::Log::Type type, const Rml::String &message ) override
	{
		char line[900];
		_snprintf( line, sizeof( line ) - 2, "RmlUi: %s", message.c_str() );
		line[sizeof( line ) - 2] = 0;
		strcat( line, "\n" );
		if ( type <= Rml::Log::LT_WARNING )
			gEngfuncs.Con_Printf( "%s", line );
		else
			gEngfuncs.Con_DPrintf( "%s", line );
		return true;
	}

	void SetClipboardText( const Rml::String &text ) override
	{
		if ( !OpenClipboard( NULL ) )
			return;
		EmptyClipboard();
		HGLOBAL h = GlobalAlloc( GMEM_MOVEABLE, text.size() + 1 );
		if ( h )
		{
			memcpy( GlobalLock( h ), text.c_str(), text.size() + 1 );
			GlobalUnlock( h );
			SetClipboardData( CF_TEXT, h );
		}
		CloseClipboard();
	}

	void GetClipboardText( Rml::String &text ) override
	{
		text.clear();
		if ( !OpenClipboard( NULL ) )
			return;
		HANDLE h = GetClipboardData( CF_TEXT );
		if ( h )
		{
			const char *p = (const char *)GlobalLock( h );
			if ( p )
				text = p;
			GlobalUnlock( h );
		}
		CloseClipboard();
	}

private:
	LONGLONG m_llStart = 0;
};

struct RcRmlFile
{
	byte *data;
	size_t size, pos;
};

class CRcRmlFiles : public Rml::FileInterface
{
public:
	Rml::FileHandle Open( const Rml::String &path ) override
	{
		int size = 0;
		byte *data = gEngfuncs.COM_LoadFile( (char *)path.c_str(), 5, &size );
		if ( !data )
			return 0;
		return (Rml::FileHandle) new RcRmlFile{ data, (size_t)size, 0 };
	}

	void Close( Rml::FileHandle file ) override
	{
		RcRmlFile *f = (RcRmlFile *)file;
		gEngfuncs.COM_FreeFile( f->data );
		delete f;
	}

	size_t Read( void *buffer, size_t size, Rml::FileHandle file ) override
	{
		RcRmlFile *f = (RcRmlFile *)file;
		if ( size > f->size - f->pos )
			size = f->size - f->pos;
		memcpy( buffer, f->data + f->pos, size );
		f->pos += size;
		return size;
	}

	bool Seek( Rml::FileHandle file, long offset, int origin ) override
	{
		RcRmlFile *f = (RcRmlFile *)file;
		long base = origin == SEEK_CUR ? (long)f->pos : origin == SEEK_END ? (long)f->size : 0;
		if ( base + offset < 0 || base + offset > (long)f->size )
			return false;
		f->pos = base + offset;
		return true;
	}

	size_t Tell( Rml::FileHandle file ) override { return ( (RcRmlFile *)file )->pos; }
	size_t Length( Rml::FileHandle file ) override { return ( (RcRmlFile *)file )->size; }
};

//-----------------------------------------------------------------------------
// event attributes: the value is a game command line
//-----------------------------------------------------------------------------
class CRcRmlCommand : public Rml::EventListener
{
public:
	CRcRmlCommand( const Rml::String &cmd ) : m_Cmd( cmd ) {}
	void ProcessEvent( Rml::Event & ) override
	{
		if ( !m_Cmd.empty() )
			gEngfuncs.pfnClientCmd( (char *)m_Cmd.c_str() );	// run next frame, out of RmlUi's event dispatch
	}
	void OnDetach( Rml::Element * ) override { delete this; }

private:
	Rml::String m_Cmd;
};

class CRcRmlEvents : public Rml::EventListenerInstancer
{
public:
	Rml::EventListener *InstanceEventListener( const Rml::String &value, Rml::Element * ) override
	{
		return new CRcRmlCommand( value );
	}
};

//-----------------------------------------------------------------------------
// the data model "cvars": each name below shows its console variable and sets it when a control changes it
//-----------------------------------------------------------------------------
struct RcRmlCvar_t
{
	const char *pszName;	// the name in the page
	const char *pszCvar;
	bool bFlag;				// 0 or 1, for a checkbox (data-checked)
};

static const RcRmlCvar_t s_RcRmlCvars[] =
{
	{ "sensitivity",	"sensitivity",		false },
	{ "volume",			"volume",			false },
	{ "music",			"MP3Volume",		false },
	{ "fov",			"default_fov",		false },
	{ "hud_scale",		"rc_hud_scale",		false },
	{ "menu_scale",		"rc_menu_scale",	false },
	{ "brightness",		"brightness",		false },
	{ "gamma",			"gamma",			false },
	{ "crosshair",		"crosshair",		true },
	{ "smooth_frames",	"rc_smoothframes",	true },
	{ "speedometer",	"rc_speedometer",	true },
	{ "subtitles",		"cl_subtitles",		true },
};

static float RcRmlCvarValue( const char *pszCvar )
{
	cvar_t *c = gEngfuncs.pfnGetCvarPointer( pszCvar );
	return c ? c->value : 0;
}

//-----------------------------------------------------------------------------
// the panel: the whole screen, drawn with RmlUi, VGUI1's mouse handed on
//-----------------------------------------------------------------------------
static CRcRmlSystem		s_RcRmlSystem;
static CRcRmlFiles		s_RcRmlFiles;
static CRcRmlRender		s_RcRmlRender;
static CRcRmlEvents		s_RcRmlEvents;
static bool				s_bRcRmlUp;			// Rml::Initialise ran
static Rml::Context		*s_pRcRmlContext;
static Rml::DataModelHandle	s_RcRmlCvarModel;
static Rml::ElementDocument	*s_pRcRmlDoc;
static char				s_szRcRmlPage[128];
static bool				s_bRcRmlDebugger;

static int RcRmlMods( void )
{
	int m = 0;
	if ( GetKeyState( VK_CONTROL ) & 0x8000 )
		m |= Rml::Input::KM_CTRL;
	if ( GetKeyState( VK_SHIFT ) & 0x8000 )
		m |= Rml::Input::KM_SHIFT;
	if ( GetKeyState( VK_MENU ) & 0x8000 )
		m |= Rml::Input::KM_ALT;
	return m;
}

class CRcRmlInput : public vgui::InputSignal
{
public:
	void cursorMoved( int x, int y, vgui::Panel * ) override
	{
		if ( s_pRcRmlContext )
			s_pRcRmlContext->ProcessMouseMove( x, y, RcRmlMods() );
	}
	void cursorEntered( vgui::Panel * ) override {}
	void cursorExited( vgui::Panel * ) override
	{
		if ( s_pRcRmlContext )
			s_pRcRmlContext->ProcessMouseLeave();
	}
	void mousePressed( vgui::MouseCode code, vgui::Panel * ) override
	{
		if ( s_pRcRmlContext )
			s_pRcRmlContext->ProcessMouseButtonDown( Button( code ), RcRmlMods() );
	}
	void mouseDoublePressed( vgui::MouseCode code, vgui::Panel *panel ) override { mousePressed( code, panel ); }
	void mouseReleased( vgui::MouseCode code, vgui::Panel * ) override
	{
		if ( s_pRcRmlContext )
			s_pRcRmlContext->ProcessMouseButtonUp( Button( code ), RcRmlMods() );
	}
	void mouseWheeled( int delta, vgui::Panel * ) override
	{
		if ( s_pRcRmlContext )
			s_pRcRmlContext->ProcessMouseWheel( (float)-delta, RcRmlMods() );	// VGUI1: up is positive
	}
	void keyPressed( vgui::KeyCode, vgui::Panel * ) override {}
	void keyTyped( vgui::KeyCode, vgui::Panel * ) override {}
	void keyReleased( vgui::KeyCode, vgui::Panel * ) override {}
	void keyFocusTicked( vgui::Panel * ) override {}

private:
	static int Button( vgui::MouseCode code )
	{
		return code == vgui::MOUSE_RIGHT ? 1 : code == vgui::MOUSE_MIDDLE ? 2 : 0;
	}
};

static void RcRml_Paint( void );

class CRcRmlPanel : public vgui::Panel
{
public:
	CRcRmlPanel() : vgui::Panel( 0, 0, ScreenWidth, ScreenHeight )
	{
		setPaintBackgroundEnabled( false );
		addInputSignal( &m_Input );
	}

protected:
	void paintBackground() override {}
	void paint() override { RcRml_Paint(); }

private:
	CRcRmlInput m_Input;
};

static CRcRmlPanel	*s_pRcRmlPanel;
static vgui::Panel	*s_pRcRmlParent;

static bool RcRml_Start( void )
{
	if ( s_bRcRmlUp )
		return s_pRcRmlContext != NULL;
	s_bRcRmlUp = true;

	Rml::SetSystemInterface( &s_RcRmlSystem );
	Rml::SetFileInterface( &s_RcRmlFiles );
	Rml::SetRenderInterface( &s_RcRmlRender );
	if ( !Rml::Initialise() )
	{
		gEngfuncs.Con_Printf( "RmlUi: could not start\n" );
		return false;
	}
	Rml::Factory::RegisterEventListenerInstancer( &s_RcRmlEvents );
	Rml::LoadFontFace( RC_RML_FONTS "Inter-Regular-recof.ttf", true );
	Rml::LoadFontFace( RC_RML_FONTS "Inter-SemiBold-recof.ttf", "Inter", Rml::Style::FontStyle::Normal, (Rml::Style::FontWeight)600 );	// font-weight: 600

	s_pRcRmlContext = Rml::CreateContext( "recof", Rml::Vector2i( ScreenWidth, ScreenHeight ) );
	if ( !s_pRcRmlContext )
		return false;
	Rml::Debugger::Initialise( s_pRcRmlContext );

	if ( Rml::DataModelConstructor model = s_pRcRmlContext->CreateDataModel( "cvars" ) )
	{
		for ( const RcRmlCvar_t &c : s_RcRmlCvars )
		{
			const char *pszCvar = c.pszCvar;
			if ( c.bFlag )
				model.BindFunc( c.pszName,
					[pszCvar]( Rml::Variant &v ) { v = RcRmlCvarValue( pszCvar ) != 0; },
					[pszCvar]( const Rml::Variant &v ) { gEngfuncs.Cvar_SetValue( (char *)pszCvar, v.Get<bool>() ? 1.0f : 0.0f ); } );
			else
				model.BindFunc( c.pszName,
					[pszCvar]( Rml::Variant &v ) { v = RcRmlCvarValue( pszCvar ); },
					[pszCvar]( const Rml::Variant &v ) { gEngfuncs.Cvar_SetValue( (char *)pszCvar, v.Get<float>() ); } );
		}
		s_RcRmlCvarModel = model.GetModelHandle();
	}
	return true;
}

// the screen is 1080 lines high for a page's dp units
static void RcRml_Fit( void )
{
	const Rml::Vector2i size( ScreenWidth, ScreenHeight );
	if ( s_pRcRmlContext->GetDimensions() != size )
		s_pRcRmlContext->SetDimensions( size );
	s_pRcRmlContext->SetDensityIndependentPixelRatio( ScreenHeight / 1080.0f );
	if ( s_pRcRmlPanel )
		s_pRcRmlPanel->setBounds( 0, 0, ScreenWidth, ScreenHeight );
}

static void RcRml_Paint( void )
{
	if ( !s_pRcRmlContext )
		return;
	RcRml_Fit();
	if ( s_RcRmlCvarModel )
		s_RcRmlCvarModel.DirtyAllVariables();
	s_pRcRmlContext->Update();
	s_RcRmlRender.Begin( ScreenWidth, ScreenHeight );
	s_pRcRmlContext->Render();
	s_RcRmlRender.End();
}

// TeamFortressViewport::UpdateCursorState: a page needs the mouse cursor
bool RcRml_Visible( void )
{
	return s_pRcRmlPanel && s_pRcRmlParent == gViewPort && s_pRcRmlPanel->isVisible();
}

static void RcRml_Show( bool bShow )
{
	if ( !gViewPort )
		return;
	if ( s_pRcRmlPanel && s_pRcRmlParent != gViewPort )
		s_pRcRmlPanel = NULL;	// a new viewport took the old one with it
	if ( !s_pRcRmlPanel )
	{
		s_pRcRmlPanel = new CRcRmlPanel();
		s_pRcRmlParent = gViewPort;
	}
	// set again on each show, so it is the viewport's last child: over every other VGUI1 screen
	s_pRcRmlPanel->setParent( NULL );
	if ( bShow )
		s_pRcRmlPanel->setParent( gViewPort );
	s_pRcRmlPanel->setVisible( bShow );
	gViewPort->UpdateCursorState();
}

static void RcRml_CloseDoc( void )
{
	if ( s_pRcRmlDoc )
	{
		s_pRcRmlDoc->Close();
		s_pRcRmlDoc = NULL;
	}
}

static void RcRml_Open( const char *pszPage )
{
	if ( !RcRml_Start() )
		return;
	RcRml_Fit();
	RcRml_CloseDoc();
	s_pRcRmlDoc = s_pRcRmlContext->LoadDocument( pszPage );
	if ( !s_pRcRmlDoc )
	{
		gEngfuncs.Con_Printf( "rml_open: could not open %s\n", pszPage );
		RcRml_Show( false );
		return;
	}
	strncpy( s_szRcRmlPage, pszPage, sizeof( s_szRcRmlPage ) - 1 );
	s_pRcRmlDoc->Show();
	RcRml_Show( true );
}

static void RcRmlOpen_f( void )
{
	if ( gEngfuncs.Cmd_Argc() < 2 )
	{
		gEngfuncs.Con_Printf( "rml_open <page>: opens an RML page, such as %s\n", RC_RML_DEMO );
		return;
	}
	RcRml_Open( gEngfuncs.Cmd_Argv( 1 ) );
}

static void RcRmlDemo_f( void )
{
	RcRml_Open( RC_RML_DEMO );
}

static void RcRmlClose_f( void )
{
	RcRml_CloseDoc();
	if ( s_bRcRmlDebugger )
	{
		Rml::Debugger::SetVisible( false );
		s_bRcRmlDebugger = false;
	}
	RcRml_Show( false );
}

static void RcRmlReload_f( void )
{
	if ( !s_pRcRmlDoc )
	{
		gEngfuncs.Con_Printf( "rml_reload: no page is open\n" );
		return;
	}
	Rml::Factory::ClearStyleSheetCache();
	Rml::Factory::ClearTemplateCache();
	char page[sizeof( s_szRcRmlPage )];
	strcpy( page, s_szRcRmlPage );
	RcRml_Open( page );
}

static void RcRmlDebug_f( void )
{
	if ( !s_pRcRmlDoc )
	{
		gEngfuncs.Con_Printf( "rml_debug: open a page first (rml_demo)\n" );
		return;
	}
	s_bRcRmlDebugger = !s_bRcRmlDebugger;
	Rml::Debugger::SetVisible( s_bRcRmlDebugger );
}

//-----------------------------------------------------------------------------
// HUD_Key_Event: the keyboard goes to the open page; true takes the key from the game
//-----------------------------------------------------------------------------
static Rml::Input::KeyIdentifier RcRmlKey( int key )
{
	using namespace Rml::Input;
	if ( key >= 'a' && key <= 'z' )
		return (KeyIdentifier)( KI_A + key - 'a' );
	if ( key >= '0' && key <= '9' )
		return (KeyIdentifier)( KI_0 + key - '0' );
	switch ( key )
	{
	case K_TAB:			return KI_TAB;
	case K_ENTER:		return KI_RETURN;
	case K_SPACE:		return KI_SPACE;
	case K_BACKSPACE:	return KI_BACK;
	case K_UPARROW:		return KI_UP;
	case K_DOWNARROW:	return KI_DOWN;
	case K_LEFTARROW:	return KI_LEFT;
	case K_RIGHTARROW:	return KI_RIGHT;
	case K_INS:			return KI_INSERT;
	case K_DEL:			return KI_DELETE;
	case K_PGDN:		return KI_NEXT;
	case K_PGUP:		return KI_PRIOR;
	case K_HOME:		return KI_HOME;
	case K_END:			return KI_END;
	case K_F8:			return KI_F8;
	}
	return KI_UNKNOWN;
}

bool RcRml_Key( int down, int key )
{
	if ( !RcRml_Visible() || !s_pRcRmlContext )
		return false;
	if ( key >= K_MOUSE1 && key <= K_MOUSE5 || key == K_MWHEELDOWN || key == K_MWHEELUP )
		return true;	// VGUI1 hands the mouse to the panel (CRcRmlInput)
	if ( key == '`' || key == '~' )
		return false;	// the console
	if ( key == K_ESCAPE )
	{
		if ( down )
			RcRmlClose_f();
		return true;
	}

	const int mods = RcRmlMods();
	const Rml::Input::KeyIdentifier ki = RcRmlKey( key );
	if ( !down )
	{
		if ( ki != Rml::Input::KI_UNKNOWN )
			s_pRcRmlContext->ProcessKeyUp( ki, mods );
		return true;
	}
	if ( ki != Rml::Input::KI_UNKNOWN )
		s_pRcRmlContext->ProcessKeyDown( ki, mods );
	if ( key >= 32 && key < 127 && !( mods & ( Rml::Input::KM_CTRL | Rml::Input::KM_ALT ) ) )
	{
		// the engine sends the unshifted character: the shifted one from the keyboard layout
		BYTE state[256];
		WCHAR wc[4];
		GetKeyboardState( state );
		const UINT vk = VkKeyScanA( (CHAR)key ) & 0xFF;
		if ( ToUnicode( vk, MapVirtualKeyA( vk, MAPVK_VK_TO_VSC ), state, wc, 4, 0 ) == 1 && wc[0] >= 32 )
			s_pRcRmlContext->ProcessTextInput( (Rml::Character)wc[0] );
	}
	return true;
}

void RcRml_Init( void )
{
	gEngfuncs.pfnAddCommand( "rml_open", RcRmlOpen_f );
	gEngfuncs.pfnAddCommand( "rml_demo", RcRmlDemo_f );
	gEngfuncs.pfnAddCommand( "rml_close", RcRmlClose_f );
	gEngfuncs.pfnAddCommand( "rml_reload", RcRmlReload_f );
	gEngfuncs.pfnAddCommand( "rml_debug", RcRmlDebug_f );
}

// IN_Shutdown, before the engine unloads client.dll; the GL context is still there
void RcRml_Shutdown( void )
{
	if ( !s_bRcRmlUp )
		return;
	s_pRcRmlDoc = NULL;
	s_RcRmlCvarModel = Rml::DataModelHandle();
	if ( s_pRcRmlContext )
		Rml::Debugger::Shutdown();
	Rml::Shutdown();
	s_pRcRmlContext = NULL;
	s_bRcRmlUp = false;
}
