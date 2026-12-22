// ReCoF (B620): smooth HUD text, rc_hud_font (rc_hudtext.cpp)
#ifndef RC_HUDTEXT_H
#define RC_HUDTEXT_H

#include "VGUI_Label.h"

// a VGUI1 label whose text RmlUi draws from Liberation Sans when rc_hud_font is 1, in its own place in VGUI's order,
// if its font is one of the Arial schemes ("credits", "chaptertitle", "creditstitle", "inventory"); with rc_hud_font 0,
// another font, or without RmlUi, it is the plain label with its bitmap font
class CRcTextLabel : public vgui::Label
{
public:
	CRcTextLabel( const char *text, int x, int y, int wide, int tall );
	~CRcTextLabel();

	void setText( int textBufferLen, const char *text ) override;
	void setText( const char *format, ... ) override;
	using vgui::Label::setFont;
	void setFont( vgui::Font *font ) override;

	void ReleaseSmooth( void );	// RmlUi is shutting down: the context goes

	CRcTextLabel *m_pNext;	// every label, for RcHudText_Shutdown

protected:
	void paint() override;

private:
	bool PaintSmooth( void );

	char	m_szText[1024];
	vgui::Font	*m_pFont;	// the font set last
	int		m_iFace;		// its scheme (RcHudText_Face), -1 not one of them, -2 not looked up yet
	bool	m_bTextDirty;
	void	*m_pCtx;		// Rml::Context
	void	*m_pBox;		// Rml::Element, the label's place
	void	*m_pTextEl;		// Rml::Element, the text
	char	m_szStyle[256];	// the place and size last given to the box
	char	m_szColor[48];	// the colour last given to the text
};

void RcHudText_Init( void );		// the cvar (HUD_Init)
void RcHudText_Shutdown( void );	// every label's context, before Rml::Shutdown

#endif
