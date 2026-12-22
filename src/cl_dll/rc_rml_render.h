// ReCoF (B600): RmlUi on the game's OpenGL context, fixed function only (the engine's context is OpenGL 1.x with
// extensions, no stencil buffer). It is RmlUi's own GL2 backend (Backends/RmlUi_Renderer_GL2.cpp, MIT licence,
// src/external/RmlUi/LICENSE.txt) changed for a host that draws its own frame: Begin saves the GL state the engine
// and the client's renderers leave (shader programs, buffer objects, texture units) and End puts it back, and the
// textures take names from a range the engine never hands out. No game headers, so the preview tool
// (tools/rml_preview) draws with the same code
#ifndef RC_RML_RENDER_H
#define RC_RML_RENDER_H

#include <RmlUi/Core/RenderInterface.h>

class CRcRmlRender : public Rml::RenderInterface
{
public:
	// the window's size in pixels; Begin and End go round each frame's Context::Render
	void Begin( int iWide, int iTall );
	void End( void );
	// B621: Begin uses the shader program, buffers and texture unit it read before instead of asking GL again; for more
	// than one Begin in a frame (the HUD's labels, rc_hudtext.cpp), when nothing between them changes those
	void KeepState( bool bKeep ) { m_bKeepState = bKeep; }

	Rml::CompiledGeometryHandle CompileGeometry( Rml::Span<const Rml::Vertex> vertices, Rml::Span<const int> indices ) override;
	void ReleaseGeometry( Rml::CompiledGeometryHandle geometry ) override;
	void RenderGeometry( Rml::CompiledGeometryHandle handle, Rml::Vector2f translation, Rml::TextureHandle texture ) override;

	Rml::TextureHandle LoadTexture( Rml::Vector2i &dimensions, const Rml::String &source ) override;
	Rml::TextureHandle GenerateTexture( Rml::Span<const Rml::byte> source, Rml::Vector2i dimensions ) override;
	void ReleaseTexture( Rml::TextureHandle texture ) override;

	void EnableScissorRegion( bool enable ) override;
	void SetScissorRegion( Rml::Rectanglei region ) override;
	void SetTransform( const Rml::Matrix4f *transform ) override;

private:
	int m_iWide = 0, m_iTall = 0;
	unsigned int m_uNextTexture = 0;
	// the state Begin found, put back by End
	int m_iProgram = 0, m_iArrayBuffer = 0, m_iElementBuffer = 0, m_iActiveTexture = 0;
	bool m_bKeepState = false;
};

// an uncompressed or run-length TGA of 24 or 32 bits, as premultiplied RGBA rows top first; false if it is not one
bool RcRml_DecodeTGA( const unsigned char *pData, size_t size, Rml::Vector<Rml::byte> &out, int &wide, int &tall );

#endif
