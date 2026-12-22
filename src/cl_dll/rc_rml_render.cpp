// ReCoF (B600): RmlUi's GL2 renderer on the game's context (see rc_rml_render.h). Derived from RmlUi's
// Backends/RmlUi_Renderer_GL2.cpp (MIT licence, Copyright (c) 2019-2026 The RmlUi Team, and contributors)
#include "rc_rml_render.h"

#include <RmlUi/Core/Core.h>
#include <RmlUi/Core/FileInterface.h>
#include <RmlUi/Core/Log.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <gl/gl.h>
#include <string.h>

#define RC_GL_TEXTURE0					0x84C0
#define RC_GL_ACTIVE_TEXTURE			0x84E0
#define RC_GL_MAX_TEXTURE_UNITS			0x84E2
#define RC_GL_ARRAY_BUFFER				0x8892
#define RC_GL_ELEMENT_ARRAY_BUFFER		0x8893
#define RC_GL_ARRAY_BUFFER_BINDING		0x8894
#define RC_GL_ELEMENT_ARRAY_BUFFER_BINDING	0x8895
#define RC_GL_CURRENT_PROGRAM			0x8B8D
#define RC_GL_VERTEX_PROGRAM_ARB		0x8620
#define RC_GL_FRAGMENT_PROGRAM_ARB		0x8804

typedef void ( APIENTRY *RcGlActiveTexture_t )( GLenum );
typedef void ( APIENTRY *RcGlBindBuffer_t )( GLenum, GLuint );
typedef void ( APIENTRY *RcGlUseProgram_t )( GLuint );

static RcGlActiveTexture_t	s_pfnActiveTexture;
static RcGlBindBuffer_t		s_pfnBindBuffer;
static RcGlUseProgram_t		s_pfnUseProgram;
static bool					s_bProcs;

// The engine gives its textures the numbers 1, 2, 3 and up as it loads them without glGenTextures, the client's
// texture manager starts at 2000 (B181), VGUI at 5810 and the Paranoia renderer at 1 << 25, so a name from
// glGenTextures could be one the engine binds later: RmlUi's textures count up from 1 << 28 instead
#define RC_RML_TEXTURE_BASE	( 1u << 28 )

static void RcRmlProcs( void )
{
	if ( s_bProcs )
		return;
	s_bProcs = true;
	s_pfnActiveTexture = (RcGlActiveTexture_t)wglGetProcAddress( "glActiveTextureARB" );
	s_pfnBindBuffer = (RcGlBindBuffer_t)wglGetProcAddress( "glBindBufferARB" );
	s_pfnUseProgram = (RcGlUseProgram_t)wglGetProcAddress( "glUseProgram" );
}

void CRcRmlRender::Begin( int iWide, int iTall )
{
	RcRmlProcs();
	m_iWide = iWide;
	m_iTall = iTall;

	// the state RmlUi changes: put back by End
	glPushAttrib( GL_ALL_ATTRIB_BITS );
	glPushClientAttrib( GL_CLIENT_ALL_ATTRIB_BITS );
	glMatrixMode( GL_TEXTURE );
	glPushMatrix();
	glLoadIdentity();
	glMatrixMode( GL_PROJECTION );
	glPushMatrix();
	glLoadIdentity();
	glOrtho( 0, iWide, iTall, 0, -10000, 10000 );
	glMatrixMode( GL_MODELVIEW );
	glPushMatrix();
	glLoadIdentity();

	// a GLSL program (the client's model and light shaders), Cg's ARB programs and buffer objects (the GPU models)
	// would take over the fixed function draws and the client-side arrays below
	if ( !m_bKeepState )
		m_iProgram = m_iArrayBuffer = m_iElementBuffer = 0;
	if ( s_pfnUseProgram )
	{
		if ( !m_bKeepState )
			glGetIntegerv( RC_GL_CURRENT_PROGRAM, &m_iProgram );
		if ( m_iProgram )
			s_pfnUseProgram( 0 );
	}
	glDisable( RC_GL_VERTEX_PROGRAM_ARB );
	glDisable( RC_GL_FRAGMENT_PROGRAM_ARB );
	if ( s_pfnBindBuffer )
	{
		if ( !m_bKeepState )
		{
			glGetIntegerv( RC_GL_ARRAY_BUFFER_BINDING, &m_iArrayBuffer );
			glGetIntegerv( RC_GL_ELEMENT_ARRAY_BUFFER_BINDING, &m_iElementBuffer );
		}
		s_pfnBindBuffer( RC_GL_ARRAY_BUFFER, 0 );
		s_pfnBindBuffer( RC_GL_ELEMENT_ARRAY_BUFFER, 0 );
	}

	// only texture unit 0 (the engine leaves the lightmap and detail units on at times)
	m_iActiveTexture = RC_GL_TEXTURE0;
	if ( s_pfnActiveTexture )
	{
		static GLint units = 0;	// B620: asked once; Begin runs for each HUD label with text (rc_hudtext.cpp)
		if ( !m_bKeepState )
			glGetIntegerv( RC_GL_ACTIVE_TEXTURE, &m_iActiveTexture );
		if ( !units )
			glGetIntegerv( RC_GL_MAX_TEXTURE_UNITS, &units );
		if ( units < 1 )
			units = 1;
		for ( int i = units - 1; i >= 0; i-- )
		{
			s_pfnActiveTexture( RC_GL_TEXTURE0 + i );
			glDisable( GL_TEXTURE_2D );
		}
	}
	glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );

	glViewport( 0, 0, iWide, iTall );
	glDisable( GL_DEPTH_TEST );
	glDepthMask( GL_FALSE );
	glDisable( GL_CULL_FACE );
	glDisable( GL_ALPHA_TEST );
	glDisable( GL_FOG );
	glDisable( GL_LIGHTING );
	glDisable( GL_STENCIL_TEST );
	glDisable( GL_SCISSOR_TEST );
	glColorMask( GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE );
	glShadeModel( GL_SMOOTH );
	glPolygonMode( GL_FRONT_AND_BACK, GL_FILL );

	glEnableClientState( GL_VERTEX_ARRAY );
	glEnableClientState( GL_COLOR_ARRAY );
	glDisableClientState( GL_TEXTURE_COORD_ARRAY );
	glDisableClientState( GL_NORMAL_ARRAY );

	// RmlUi's colours are premultiplied
	glEnable( GL_BLEND );
	glBlendFunc( GL_ONE, GL_ONE_MINUS_SRC_ALPHA );
}

void CRcRmlRender::End( void )
{
	if ( s_pfnBindBuffer )
	{
		s_pfnBindBuffer( RC_GL_ARRAY_BUFFER, m_iArrayBuffer );
		s_pfnBindBuffer( RC_GL_ELEMENT_ARRAY_BUFFER, m_iElementBuffer );
	}
	if ( s_pfnUseProgram && m_iProgram )
		s_pfnUseProgram( m_iProgram );

	glMatrixMode( GL_TEXTURE );
	glPopMatrix();
	glMatrixMode( GL_PROJECTION );
	glPopMatrix();
	glMatrixMode( GL_MODELVIEW );
	glPopMatrix();
	glPopClientAttrib();
	glPopAttrib();	// the enables, the texture bindings of every unit and the active unit
	if ( s_pfnActiveTexture )
		s_pfnActiveTexture( m_iActiveTexture );
}

struct RcRmlGeometry
{
	Rml::Span<const Rml::Vertex> vertices;
	Rml::Span<const int> indices;
};

Rml::CompiledGeometryHandle CRcRmlRender::CompileGeometry( Rml::Span<const Rml::Vertex> vertices, Rml::Span<const int> indices )
{
	// RmlUi keeps the vertices and indices until ReleaseGeometry
	return reinterpret_cast<Rml::CompiledGeometryHandle>( new RcRmlGeometry{ vertices, indices } );
}

void CRcRmlRender::ReleaseGeometry( Rml::CompiledGeometryHandle geometry )
{
	delete reinterpret_cast<RcRmlGeometry *>( geometry );
}

void CRcRmlRender::RenderGeometry( Rml::CompiledGeometryHandle handle, Rml::Vector2f translation, Rml::TextureHandle texture )
{
	const RcRmlGeometry *g = reinterpret_cast<const RcRmlGeometry *>( handle );
	const Rml::Vertex *v = g->vertices.data();

	glPushMatrix();
	glTranslatef( translation.x, translation.y, 0 );

	glVertexPointer( 2, GL_FLOAT, sizeof( Rml::Vertex ), &v[0].position );
	glColorPointer( 4, GL_UNSIGNED_BYTE, sizeof( Rml::Vertex ), &v[0].colour );

	if ( !texture )
	{
		glDisable( GL_TEXTURE_2D );
		glDisableClientState( GL_TEXTURE_COORD_ARRAY );
	}
	else
	{
		glEnable( GL_TEXTURE_2D );
		glBindTexture( GL_TEXTURE_2D, (GLuint)texture );
		glEnableClientState( GL_TEXTURE_COORD_ARRAY );
		glTexCoordPointer( 2, GL_FLOAT, sizeof( Rml::Vertex ), &v[0].tex_coord );
	}

	glDrawElements( GL_TRIANGLES, (GLsizei)g->indices.size(), GL_UNSIGNED_INT, g->indices.data() );

	glPopMatrix();
}

void CRcRmlRender::EnableScissorRegion( bool enable )
{
	if ( enable )
		glEnable( GL_SCISSOR_TEST );
	else
		glDisable( GL_SCISSOR_TEST );
}

void CRcRmlRender::SetScissorRegion( Rml::Rectanglei region )
{
	glScissor( region.Left(), m_iTall - region.Bottom(), region.Width(), region.Height() );
}

void CRcRmlRender::SetTransform( const Rml::Matrix4f *transform )
{
	if ( transform )
	{
		if ( std::is_same_v<Rml::Matrix4f, Rml::ColumnMajorMatrix4f> )
			glLoadMatrixf( transform->data() );
		else
			glLoadMatrixf( transform->Transpose().data() );
	}
	else
		glLoadIdentity();
}

bool RcRml_DecodeTGA( const unsigned char *p, size_t size, Rml::Vector<Rml::byte> &out, int &wide, int &tall )
{
	if ( size < 18 )
		return false;
	const int idLength = p[0], colourMap = p[1], type = p[2];
	wide = p[12] | ( p[13] << 8 );
	tall = p[14] | ( p[15] << 8 );
	const int bpp = p[16] / 8;
	const bool topFirst = ( p[17] & 32 ) != 0;
	if ( colourMap || ( type != 2 && type != 10 ) || ( bpp != 3 && bpp != 4 ) || wide <= 0 || tall <= 0 )
		return false;

	const unsigned char *src = p + 18 + idLength, *end = p + size;
	const size_t count = (size_t)wide * tall;
	Rml::Vector<Rml::byte> pixels( count * bpp );
	if ( type == 2 )
	{
		if ( (size_t)( end - src ) < pixels.size() )
			return false;
		memcpy( pixels.data(), src, pixels.size() );
	}
	else
	{
		// run-length: a header byte, then one pixel repeated (bit 7) or that many raw pixels
		size_t done = 0;
		while ( done < count )
		{
			if ( src >= end )
				return false;
			const int head = *src++, n = ( head & 127 ) + 1;
			if ( done + n > count )
				return false;
			if ( head & 128 )
			{
				if ( end - src < bpp )
					return false;
				for ( int i = 0; i < n; i++ )
					memcpy( &pixels[( done + i ) * bpp], src, bpp );
				src += bpp;
			}
			else
			{
				if ( end - src < n * bpp )
					return false;
				memcpy( &pixels[done * bpp], src, (size_t)n * bpp );
				src += n * bpp;
			}
			done += n;
		}
	}

	// BGR(A) to premultiplied RGBA, top row first
	out.resize( count * 4 );
	for ( int y = 0; y < tall; y++ )
	{
		const Rml::byte *s = &pixels[(size_t)y * wide * bpp];
		Rml::byte *d = &out[(size_t)( topFirst ? y : tall - 1 - y ) * wide * 4];
		for ( int x = 0; x < wide; x++, s += bpp, d += 4 )
		{
			const int a = bpp == 4 ? s[3] : 255;
			d[0] = (Rml::byte)( s[2] * a / 255 );
			d[1] = (Rml::byte)( s[1] * a / 255 );
			d[2] = (Rml::byte)( s[0] * a / 255 );
			d[3] = (Rml::byte)a;
		}
	}
	return true;
}

// B615: a picture DevIL reads (PNG, JPG, BMP and the rest; DevIL.dll is the game's, loaded with client.dll), as
// premultiplied RGBA from the top row down. Its functions are looked up, so client.dll's import of DevIL stays as it was
static bool RcRml_DecodeDevIL( const char *pszName, const unsigned char *p, size_t size, Rml::Vector<Rml::byte> &out, int &wide, int &tall )
{
	typedef void ( __stdcall *Init_t )( void );
	typedef void ( __stdcall *Images_t )( int, unsigned int * );
	typedef void ( __stdcall *Bind_t )( unsigned int );
	typedef unsigned int ( __stdcall *TypeFromExt_t )( const char * );
	typedef unsigned char ( __stdcall *LoadL_t )( unsigned int, const void *, unsigned int );
	typedef unsigned char ( __stdcall *Convert_t )( unsigned int, unsigned int );
	typedef unsigned char *( __stdcall *Data_t )( void );
	typedef int ( __stdcall *GetInt_t )( unsigned int );
	typedef unsigned char ( __stdcall *Enable_t )( unsigned int );
	typedef unsigned char ( __stdcall *Origin_t )( unsigned int );
	static HMODULE s_hIL;
	static bool s_bInit;
	if ( !s_hIL && !( s_hIL = GetModuleHandleA( "DevIL.dll" ) ) && !( s_hIL = LoadLibraryA( "DevIL.dll" ) ) )
		return false;	// the game has it loaded; tools/rml_preview loads the game's copy
	Init_t ilInit = (Init_t)GetProcAddress( s_hIL, "ilInit" );
	Images_t ilGenImages = (Images_t)GetProcAddress( s_hIL, "ilGenImages" );
	Images_t ilDeleteImages = (Images_t)GetProcAddress( s_hIL, "ilDeleteImages" );
	Bind_t ilBindImage = (Bind_t)GetProcAddress( s_hIL, "ilBindImage" );
	TypeFromExt_t ilTypeFromExt = (TypeFromExt_t)GetProcAddress( s_hIL, "ilTypeFromExt" );
	LoadL_t ilLoadL = (LoadL_t)GetProcAddress( s_hIL, "ilLoadL" );
	Convert_t ilConvertImage = (Convert_t)GetProcAddress( s_hIL, "ilConvertImage" );
	Data_t ilGetData = (Data_t)GetProcAddress( s_hIL, "ilGetData" );
	GetInt_t ilGetInteger = (GetInt_t)GetProcAddress( s_hIL, "ilGetInteger" );
	Enable_t ilEnable = (Enable_t)GetProcAddress( s_hIL, "ilEnable" );
	Origin_t ilOriginFunc = (Origin_t)GetProcAddress( s_hIL, "ilOriginFunc" );
	if ( !ilInit || !ilGenImages || !ilDeleteImages || !ilBindImage || !ilTypeFromExt || !ilLoadL || !ilConvertImage ||
		!ilGetData || !ilGetInteger || !ilEnable || !ilOriginFunc )
		return false;
	if ( !s_bInit )
	{
		ilInit();
		s_bInit = true;
	}

	const unsigned int type = ilTypeFromExt( pszName );
	if ( !type )
		return false;
	unsigned int image = 0;
	ilGenImages( 1, &image );
	ilBindImage( image );
	ilEnable( 0x0600 );			// IL_ORIGIN_SET
	ilOriginFunc( 0x0602 );		// IL_ORIGIN_UPPER_LEFT
	bool ok = ilLoadL( type, p, (unsigned int)size ) && ilConvertImage( 0x1908 /* IL_RGBA */, 0x1401 /* IL_UNSIGNED_BYTE */ );
	if ( ok )
	{
		wide = ilGetInteger( 0x0DE4 );	// IL_IMAGE_WIDTH
		tall = ilGetInteger( 0x0DE5 );	// IL_IMAGE_HEIGHT
		const unsigned char *src = ilGetData();
		ok = src && wide > 0 && tall > 0 && wide <= 4096 && tall <= 4096;
		if ( ok )
		{
			out.resize( (size_t)wide * tall * 4 );
			for ( size_t i = 0; i < (size_t)wide * tall; i++ )
			{
				const unsigned int a = src[i * 4 + 3];
				out[i * 4 + 0] = (Rml::byte)( src[i * 4 + 0] * a / 255 );
				out[i * 4 + 1] = (Rml::byte)( src[i * 4 + 1] * a / 255 );
				out[i * 4 + 2] = (Rml::byte)( src[i * 4 + 2] * a / 255 );
				out[i * 4 + 3] = (Rml::byte)a;
			}
		}
	}
	ilBindImage( 0 );
	ilDeleteImages( 1, &image );
	return ok;
}

Rml::TextureHandle CRcRmlRender::LoadTexture( Rml::Vector2i &dimensions, const Rml::String &source )
{
	Rml::FileInterface *files = Rml::GetFileInterface();
	Rml::FileHandle f = files->Open( source );
	if ( !f )
		return {};
	const size_t size = files->Length( f );
	Rml::Vector<unsigned char> data( size );
	const size_t got = files->Read( data.data(), size, f );
	files->Close( f );

	Rml::Vector<Rml::byte> rgba;
	int wide, tall;
	if ( got != size || ( !RcRml_DecodeTGA( data.data(), size, rgba, wide, tall ) &&
		!RcRml_DecodeDevIL( source.c_str(), data.data(), size, rgba, wide, tall ) ) )	// B615: PNG, JPG and the rest
	{
		Rml::Log::Message( Rml::Log::LT_WARNING, "%s: not a picture the game reads (TGA, PNG, JPG or BMP)", source.c_str() );
		return {};
	}
	dimensions = { wide, tall };
	return GenerateTexture( { rgba.data(), rgba.size() }, dimensions );
}

Rml::TextureHandle CRcRmlRender::GenerateTexture( Rml::Span<const Rml::byte> source, Rml::Vector2i dimensions )
{
	const GLuint name = RC_RML_TEXTURE_BASE + ++m_uNextTexture;

	GLint old = 0;
	glGetIntegerv( GL_TEXTURE_BINDING_2D, &old );
	glBindTexture( GL_TEXTURE_2D, name );
	glPixelStorei( GL_UNPACK_ALIGNMENT, 4 );
	glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA8, dimensions.x, dimensions.y, 0, GL_RGBA, GL_UNSIGNED_BYTE, source.data() );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT );	// RmlUi's tiled decorators repeat
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT );
	glBindTexture( GL_TEXTURE_2D, old );	// the engine remembers the texture it bound last (GL_Bind)
	return (Rml::TextureHandle)name;
}

void CRcRmlRender::ReleaseTexture( Rml::TextureHandle texture )
{
	GLuint name = (GLuint)texture;
	glDeleteTextures( 1, &name );
}
