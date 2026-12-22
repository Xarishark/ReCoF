/*
* Game-Deception Blank Wrapper v2
* Copyright (c) Crusader 2002
*/

/*
* Useful ogl functions for half-life including hooked extensions
*/

#include "opengl32.h"

/*
//booleans 
bool wall=true;
bool lambert=true;
bool smoke=true;
bool bSmoke=true;
bool flash=true;
bool bFlash=true;
bool modelviewport=false;
bool cross=false;
bool ch=true;


GLuint base; // for bitmap font
HDC hDC;

GLvoid BuildFont(GLvoid) // loads the opengl font into memory
{
	hDC=wglGetCurrentDC();
	HFONT	font;										
	HFONT	oldfont;									
	base = (*orig_glGenLists)(96);								
	font = CreateFont(-10,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,ANSI_CHARSET,OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,FF_DONTCARE|DEFAULT_PITCH,
	"Verdana");
	oldfont = (HFONT)SelectObject(hDC, font);           
	wglUseFontBitmaps(hDC, 32, 96, base);				
	SelectObject(hDC, oldfont);							
	DeleteObject(font);									
}

//////////////////////////////////////////////////////////////////////////////////////////////////


GLvoid KillFont(GLvoid)									
{
	(*orig_glDeleteLists)(base, 96);
}

//////////////////////////////////////////////////////////////////////////////////////////////////
void DrawText(float x, float y,float r, float g, float b, const char *fmt, ...)
{
	char		text[256];								
	va_list		ap;										
	
	if (fmt == NULL)									
		return;											
	
	va_start(ap, fmt);									
	vsprintf(text, fmt, ap);						
	va_end(ap);

	GLfloat  curcolor[4], position[4];
	(*orig_glPushAttrib)(GL_ALL_ATTRIB_BITS);
	(*orig_glGetFloatv)(GL_CURRENT_COLOR, curcolor);
	(*orig_glGetFloatv)(GL_CURRENT_RASTER_POSITION, position);
	(*orig_glDisable)(GL_TEXTURE_2D); 
	(*orig_glColor4f)(0.0f,0.0f,0.0f,1.0f);
	(*orig_glRasterPos2f)(x+1,y+1);

	//glPrint(text) - shadow
	(*orig_glPushAttrib)(GL_LIST_BIT);							
	(*orig_glListBase)(base - 32);								
	(*orig_glCallLists)(strlen(text), GL_UNSIGNED_BYTE, text);	
	(*orig_glPopAttrib)();										
	(*orig_glEnable)(GL_TEXTURE_2D); 

	(*orig_glDisable)(GL_TEXTURE_2D); 
	(*orig_glColor4f)(r,g,b,1.0f);
	(*orig_glRasterPos2f)(x,y);
	(*orig_glColor4f)(r,g,b,1.0f);

	//glPrint(text);
	(*orig_glPushAttrib)(GL_LIST_BIT);							
	(*orig_glListBase)(base - 32);								
	(*orig_glCallLists)(strlen(text), GL_UNSIGNED_BYTE, text);	
	(*orig_glPopAttrib)();										
	(*orig_glEnable)(GL_TEXTURE_2D); 

    //restore ogl 
    (*orig_glPopAttrib)();
    (*orig_glColor4fv)(curcolor);
    (*orig_glRasterPos2f)(position[0],position[1]);
}
*/

void sys_glMultiTexCoord2fARB(GLenum target, GLfloat s, GLfloat t)
{
	orig_glMultiTexCoord2fARB(target,s,t);
}

void sys_glActiveTextureARB(GLenum target)
{
	orig_glActiveTextureARB(target);
}

void sys_BindTextureEXT(GLenum target, GLuint texture)
{
	orig_BindTextureEXT(target,texture);
}

void sys_glAlphaFunc (GLenum func,  GLclampf ref)
{
	(*orig_glAlphaFunc) (func, ref);
}

void sys_glBegin (GLenum mode)
{   // tells HL not to draw a wall when depth testing is disabled.
/*	if(wall)
	if((mode == GL_TRIANGLE_STRIP) || mode == GL_TRIANGLE_FAN) 
		{
			glDisable(GL_DEPTH_TEST);
	}

		if(smoke)
		{
			GLfloat smokecol[4];
			(*orig_glGetFloatv)(GL_CURRENT_COLOR, smokecol);
			if((smokecol[0]==smokecol[1]) && (smokecol[0]==smokecol[2]) && (smokecol[0]!=0.0) && (smokecol[0]!=1.0))
				bSmoke=true;
			else 
				bSmoke=false;
		}
		if(flash)
		{
			GLfloat flashcol[4];
			(*orig_glGetFloatv)(GL_CURRENT_COLOR, flashcol);
			if(flashcol[0]==1.0 && flashcol[1]==1.0 && flashcol[2]==1.0)
				bFlash=true;
			else
				bFlash=false;
		}
*/
//	if(mode == GL_TRIANGLE_STRIP)
//	{
//		glDisable(GL_DEPTH_TEST);
//	}

	(*orig_glBegin) (mode);
}

void sys_glBitmap (GLsizei width,  GLsizei height,  GLfloat xorig,  GLfloat yorig,  GLfloat xmove,  GLfloat ymove,  const GLubyte *bitmap)
{
	(*orig_glBitmap) (width, height, xorig, yorig, xmove, ymove, bitmap);
}

void sys_glBlendFunc (GLenum sfactor,  GLenum dfactor)
{
	(*orig_glBlendFunc) (sfactor, dfactor);
}

void sys_glClear (GLbitfield mask)
{
	// buz: clear also stencil buffer
/*	int hasStencil;
	glGetIntegerv(GL_STENCIL_BITS, &hasStencil);
	if (hasStencil)
	{
		mask |= GL_STENCIL_BUFFER_BIT;
		glClearStencil(0);
	//	glStencilMask(0); // dont write stencil by default
	}*/

	(*orig_glClear)(mask); 
}

void sys_glClearAccum (GLfloat red,  GLfloat green,  GLfloat blue,  GLfloat alpha)
{
	(*orig_glClearAccum) (red, green, blue, alpha);
}

void sys_glClearColor (GLclampf red,  GLclampf green,  GLclampf blue,  GLclampf alpha)
{
	(*orig_glClearColor) (red, green, blue, alpha);
}

void sys_glColor3f (GLfloat red,  GLfloat green,  GLfloat blue)
{
	(*orig_glColor3f) (red, green, blue);
}

void sys_glColor3ub (GLubyte red,  GLubyte green,  GLubyte blue)
{
	(*orig_glColor3ub) (red, green, blue);
}

void sys_glColor3ubv (const GLubyte *v)
{
	(*orig_glColor3ubv) (v);
}

void sys_glColor4f (GLfloat red,  GLfloat green,  GLfloat blue,  GLfloat alpha)
{
	(*orig_glColor4f) (red, green, blue, alpha);
}

void sys_glColor4ub (GLubyte red,  GLubyte green,  GLubyte blue,  GLubyte alpha)
{
	(*orig_glColor4ub) (red, green, blue, alpha);
}

void sys_glCullFace (GLenum mode)
{
	(*orig_glCullFace) (mode);
}

void sys_glDeleteTextures (GLsizei n,  const GLuint *textures)
{
	(*orig_glDeleteTextures) (n, textures);
}

void sys_glDepthFunc (GLenum func)
{
	(*orig_glDepthFunc) (func);
}

void sys_glDepthMask (GLboolean flag)
{
	(*orig_glDepthMask) (flag);
}

void sys_glDepthRange (GLclampd zNear,  GLclampd zFar)
{
	// buz
	if (zNear == 0 && (zFar == 0.5 || zFar == 1))
		zFar = 0.8;
	(*orig_glDepthRange) (zNear, zFar);
}

void sys_glDisable (GLenum cap)
{
	(*orig_glDisable) (cap);
}

void sys_glEnable (GLenum cap)
{
/*	if ((cross) && (!ch))
	{
		(*orig_glPushMatrix)(); 
		(*orig_glLoadIdentity)(); 
		(*orig_glDisable)(GL_TEXTURE_2D);
		(*orig_glEnable)(GL_BLEND);

		GLint iDim[4];

		(*orig_glGetIntegerv)(GL_VIEWPORT, iDim); 
		(*orig_glColor4f)(1.0f, 1.0f, 0.0f, 1.0f); 
		(*orig_glLineWidth)(1.0f); 

		(*orig_glBegin)(GL_LINES); 
		(*orig_glVertex2i)(iDim[2]/2, (iDim[3]/2)-22); 
		(*orig_glVertex2i)(iDim[2]/2, (iDim[3]/2)-2); 

		(*orig_glVertex2i)(iDim[2]/2, (iDim[3]/2)+2); 
		(*orig_glVertex2i)(iDim[2]/2, (iDim[3]/2)+22); 

		(*orig_glVertex2i)((iDim[2]/2)-22, iDim[3]/2); 
		(*orig_glVertex2i)((iDim[2]/2)-2, iDim[3]/2); 

		(*orig_glVertex2i)((iDim[2]/2)+2, iDim[3]/2); 
		(*orig_glVertex2i)((iDim[2]/2)+22, iDim[3]/2); 
		(*orig_glEnd)(); 

		(*orig_glDisable)(GL_BLEND);
		(*orig_glEnable)(GL_TEXTURE_2D); 
		(*orig_glPopMatrix)();
	}

	ch=true;
*/
	(*orig_glEnable) (cap);
}

void sys_glEnd (void)
{
	(*orig_glEnd) ();
}

// ReCoF VR (client.dll rc_vr.cpp, only with -vr): while an eye is drawn into its framebuffer, the engine's
// projection (glFrustum in GL_PROJECTION mode, from R_SetupGL) takes the headset eye's four tangents, and a
// viewport of the window's size (R_PolyBlend, GLBeginHud) or of the eye's size with the engine's window offsets
// (R_SetupGL) covers the whole eye framebuffer. The swap calls the client first, which puts the 2D on its screen
// and hands both eyes to SteamVR. Without -vr nothing is set and every call goes straight through
static int		s_iRcVrEye;
static float	s_rgRcVrTan[ 4 ];
static int		s_iRcVrEyeW, s_iRcVrEyeH, s_iRcVrWinW, s_iRcVrWinH;
static void		( __stdcall *s_pfnRcVrSwap )( HDC );

void __stdcall sys_RcVrSetEye( int active, float l, float r, float b, float t, int eyeW, int eyeH, int winW, int winH )
{
	s_iRcVrEye = active;
	s_rgRcVrTan[ 0 ] = l;
	s_rgRcVrTan[ 1 ] = r;
	s_rgRcVrTan[ 2 ] = b;
	s_rgRcVrTan[ 3 ] = t;
	s_iRcVrEyeW = eyeW;
	s_iRcVrEyeH = eyeH;
	s_iRcVrWinW = winW;
	s_iRcVrWinH = winH;
}

void __stdcall sys_RcVrSetSwapHook( void ( __stdcall *pfn )( HDC ) )
{
	s_pfnRcVrSwap = pfn;
}

void sys_glFrustum (GLdouble left,  GLdouble right,  GLdouble bottom,  GLdouble top,  GLdouble zNear,  GLdouble zFar)
{
	if ( s_iRcVrEye )
	{
		GLint mode = 0;
		(*orig_glGetIntegerv) ( GL_MATRIX_MODE, &mode );
		if ( mode == GL_PROJECTION )
		{
			// a nearer plane (the engine's 4 units are 11 cm in a headset): a gun raised to the eye is not cut
			if ( zNear > 2 )
				zNear = 2;
			(*orig_glFrustum) ( s_rgRcVrTan[ 0 ] * zNear, s_rgRcVrTan[ 1 ] * zNear, s_rgRcVrTan[ 2 ] * zNear, s_rgRcVrTan[ 3 ] * zNear, zNear, zFar );
			return;
		}
	}
	(*orig_glFrustum) (left, right, bottom, top, zNear, zFar);
}

void sys_glOrtho (GLdouble left,  GLdouble right,  GLdouble bottom,  GLdouble top,  GLdouble zNear,  GLdouble zFar)
{
	(*orig_glOrtho) (left, right, bottom, top, zNear, zFar);
}

void sys_glPopMatrix (void)
{
	(*orig_glPopMatrix) ();
}

void sys_glPopName (void)
{
	(*orig_glPopName) ();
}

void sys_glPrioritizeTextures (GLsizei n,  const GLuint *textures,  const GLclampf *priorities)
{
	(*orig_glPrioritizeTextures) (n, textures, priorities);
}

void sys_glPushAttrib (GLbitfield mask)
{
	(*orig_glPushAttrib) (mask);
}

void sys_glPushClientAttrib (GLbitfield mask)
{
	(*orig_glPushClientAttrib) (mask);
}

void sys_glPushMatrix (void)
{
	(*orig_glPushMatrix) ();
}

void sys_glRotatef (GLfloat angle,  GLfloat x,  GLfloat y,  GLfloat z)
{
	(*orig_glRotatef) (angle, x, y, z);
}

void sys_glShadeModel (GLenum mode)
{
	(*orig_glShadeModel) (mode);
}

void sys_glTexCoord2f (GLfloat s,  GLfloat t)
{
	(*orig_glTexCoord2f) (s, t);
}

void sys_glTexEnvf (GLenum target,  GLenum pname,  GLfloat param)
{
	(*orig_glTexEnvf) (target, pname, param);
}

void sys_glTexImage2D (GLenum target,  GLint level,  GLint internalformat,  GLsizei width,  GLsizei height,  GLint border,  GLenum format,  GLenum type,  const GLvoid *pixels)
{
	(*orig_glTexImage2D) (target, level, internalformat, width, height, border, format, type, pixels);
}

void sys_glTexParameterf (GLenum target,  GLenum pname,  GLfloat param)
{
	(*orig_glTexParameterf) (target, pname, param);
}

void sys_glTranslated (GLdouble x,  GLdouble y,  GLdouble z)
{
	(*orig_glTranslated) (x, y, z);
}

void sys_glTranslatef (GLfloat x,  GLfloat y,  GLfloat z)
{
	(*orig_glTranslatef) (x, y, z);
}

void sys_glVertex2f (GLfloat x,  GLfloat y)
{
/*	if(bFlash && flash)
	{
			GLfloat flashcol[4]; 
			(*orig_glGetFloatv)(GL_CURRENT_COLOR, flashcol); // we store the color and ...
			(*orig_glColor4f)(flashcol[0],flashcol[1],flashcol[2],0.01f);	// call the color but with very low alpha (trans)
			bFlash=false;
		}
*/
	(*orig_glVertex2f) (x, y);
}

void sys_glVertex3f (GLfloat x,  GLfloat y,  GLfloat z)
{
/*	if(lambert)
	{
		glColor3f(1.0f,1.0f,1.0f);
	}

*/
	(*orig_glVertex3f) (x, y, z);
}

void sys_glVertex3fv (const GLfloat *v)
{
/*	modelviewport=true;

	if(bSmoke && smoke) // leave this function if hl draws smoke
	{
		return;
	}

	
*/
	(*orig_glVertex3fv) (v);
}

void sys_glViewport (GLint x,  GLint y,  GLsizei width,  GLsizei height)
{
	// ReCoF VR: the eye framebuffer's whole area (see sys_RcVrSetEye)
	if ( s_iRcVrEye && ( ( width - s_iRcVrWinW + 2u <= 4u && height - s_iRcVrWinH + 2u <= 4u ) ||
		( width - s_iRcVrEyeW + 2u <= 4u && height - s_iRcVrEyeH + 2u <= 4u ) ) )
	{
		(*orig_glViewport) ( 0, 0, s_iRcVrEyeW, s_iRcVrEyeH );
		return;
	}
	(*orig_glViewport) (x, y, width, height);
}

//-----------------------------------------------------------------------------
// ReCoF (B599): scaled fullscreen. With -rc_scaled the game draws at the size it was given into a framebuffer object,
// its window is made to cover the whole monitor, and each buffer swap scales the picture to the window (the aspect
// ratio kept with black bars, or stretched with -rc_scaled_stretch). The display mode never changes, so alt-tab is
// instant and OBS and Discord can capture the window. The engine keeps the size of its video mode (game->GetWindowRect
// gives the mode's width and height, WM_MOVE only the place), so it goes on drawing at that size; the mouse messages
// are mapped from the window's pixels to the game's, so the menus answer where the cursor is.
//-----------------------------------------------------------------------------
void __cdecl add_log (const char * fmt, ...);

#ifndef GL_FRAMEBUFFER
#define GL_FRAMEBUFFER					0x8D40
#define GL_READ_FRAMEBUFFER				0x8CA8
#define GL_DRAW_FRAMEBUFFER				0x8CA9
#define GL_RENDERBUFFER					0x8D41
#define GL_COLOR_ATTACHMENT0			0x8CE0
#define GL_DEPTH_STENCIL_ATTACHMENT		0x821A
#define GL_DEPTH24_STENCIL8				0x88F0
#define GL_FRAMEBUFFER_COMPLETE			0x8CD5
#endif

typedef void	( APIENTRY *RcGenFb_t )( GLsizei, GLuint * );
typedef void	( APIENTRY *RcBindFb_t )( GLenum, GLuint );
typedef void	( APIENTRY *RcFbRb_t )( GLenum, GLenum, GLenum, GLuint );
typedef void	( APIENTRY *RcRbStorage_t )( GLenum, GLenum, GLsizei, GLsizei );
typedef GLenum	( APIENTRY *RcFbStatus_t )( GLenum );
typedef void	( APIENTRY *RcBlit_t )( GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum );
typedef void	( APIENTRY *RcDelFb_t )( GLsizei, const GLuint * );

static struct
{
	RcGenFb_t		GenFramebuffers, GenRenderbuffers;
	RcBindFb_t		BindFramebuffer, BindRenderbuffer;
	RcFbRb_t		FramebufferRenderbuffer;
	RcRbStorage_t	RenderbufferStorage;
	RcFbStatus_t	CheckFramebufferStatus;
	RcBlit_t		BlitFramebuffer;
	RcDelFb_t		DeleteFramebuffers, DeleteRenderbuffers;
} s_rcgl;

int			g_iRcScaledFbo;					// the game's framebuffer while scaled fullscreen draws, else 0 (OtherOGL.cpp)
static int	s_iRcScaled = -1;				// -1 not decided yet, 0 off, 1 on
static bool	s_bRcStretch;
static HWND	s_hRcWnd;
static WNDPROC s_pfnRcWndProc;
static GLuint s_uRcColor, s_uRcDepth;
static int	s_iRcW, s_iRcH;					// the game's size, the framebuffer's
static int	s_iRcDx, s_iRcDy, s_iRcDw = 1, s_iRcDh = 1;	// where the picture goes in the window
static RECT	s_rcRcMonitor;

static PROC RcGL( const char *pszCore, const char *pszExt )
{
	PROC p = orig_wglGetProcAddress( pszCore );
	return p ? p : orig_wglGetProcAddress( pszExt );
}

// the game's framebuffer stands in for the window's: a bind of 0 binds it
static void APIENTRY sys_RcBindFramebuffer( GLenum target, GLuint fb )
{
	s_rcgl.BindFramebuffer( target, ( !fb && g_iRcScaledFbo ) ? (GLuint)g_iRcScaledFbo : fb );
}

// the window's pixels to the game's, for the mouse messages
static LRESULT CALLBACK RcScaledWndProc( HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam )
{
	if ( g_iRcScaledFbo && uMsg >= WM_MOUSEFIRST && uMsg <= 0x020D && uMsg != 0x020A )	// not the wheels
	{
		int x = (short)LOWORD( lParam ), y = (short)HIWORD( lParam );
		x = ( x - s_iRcDx ) * s_iRcW / s_iRcDw;
		y = ( y - s_iRcDy ) * s_iRcH / s_iRcDh;
		x = x < 0 ? 0 : x >= s_iRcW ? s_iRcW - 1 : x;
		y = y < 0 ? 0 : y >= s_iRcH ? s_iRcH - 1 : y;
		lParam = MAKELPARAM( x, y );
	}
	return CallWindowProc( s_pfnRcWndProc, hWnd, uMsg, wParam, lParam );
}

// hw.dll's VGUI surfaces size their projection and their root panels with GetClientRect and ClientToScreen on the
// game window (vgui_EngineSurfaceHW.cpp, vgui_intwrap.cpp, vgui_intwrap2.cpp): for them the window is the game's
// size, and a point of it is where the scaled picture shows it on the screen. hw.dll's imports of the three
// functions are pointed at these; the client's mouse look (GetCursorPos and SetCursorPos) keeps the real cursor.
typedef BOOL ( WINAPI *RcClientRect_t )( HWND, LPRECT );
typedef BOOL ( WINAPI *RcPoint_t )( HWND, LPPOINT );
static RcClientRect_t	s_pfnRcGetClientRect;
static RcPoint_t		s_pfnRcClientToScreen, s_pfnRcScreenToClient;

static BOOL WINAPI RcVirtGetClientRect( HWND hWnd, LPRECT prc )
{
	if ( g_iRcScaledFbo && hWnd == s_hRcWnd && prc )
	{
		SetRect( prc, 0, 0, s_iRcW, s_iRcH );
		return TRUE;
	}
	return s_pfnRcGetClientRect( hWnd, prc );
}

static BOOL WINAPI RcVirtClientToScreen( HWND hWnd, LPPOINT pt )
{
	if ( g_iRcScaledFbo && hWnd == s_hRcWnd && pt )
	{
		pt->x = s_rcRcMonitor.left + s_iRcDx + pt->x * s_iRcDw / s_iRcW;
		pt->y = s_rcRcMonitor.top + s_iRcDy + pt->y * s_iRcDh / s_iRcH;
		return TRUE;
	}
	return s_pfnRcClientToScreen( hWnd, pt );
}

static BOOL WINAPI RcVirtScreenToClient( HWND hWnd, LPPOINT pt )
{
	if ( g_iRcScaledFbo && hWnd == s_hRcWnd && pt )
	{
		pt->x = ( pt->x - s_rcRcMonitor.left - s_iRcDx ) * s_iRcW / s_iRcDw;
		pt->y = ( pt->y - s_rcRcMonitor.top - s_iRcDy ) * s_iRcH / s_iRcDh;
		return TRUE;
	}
	return s_pfnRcScreenToClient( hWnd, pt );
}

// points a module's import of a user32 function at another
static void RcHookImport( HMODULE hMod, const char *pszFunc, void *pfnNew )
{
	FARPROC pfnOld = GetProcAddress( GetModuleHandleA( "user32.dll" ), pszFunc );
	BYTE *base = (BYTE *)hMod;
	if ( !hMod || !pfnOld )
		return;
	IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)( base + ( (IMAGE_DOS_HEADER *)base )->e_lfanew );
	IMAGE_DATA_DIRECTORY *dir = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
	if ( !dir->VirtualAddress )
		return;
	for ( IMAGE_IMPORT_DESCRIPTOR *imp = (IMAGE_IMPORT_DESCRIPTOR *)( base + dir->VirtualAddress ); imp->Name; imp++ )
	{
		if ( _stricmp( (const char *)( base + imp->Name ), "user32.dll" ) )
			continue;
		for ( DWORD *slot = (DWORD *)( base + imp->FirstThunk ); *slot; slot++ )
		{
			if ( *slot != (DWORD)pfnOld )
				continue;
			DWORD dwOld;
			if ( VirtualProtect( slot, sizeof( DWORD ), PAGE_READWRITE, &dwOld ) )
			{
				*slot = (DWORD)pfnNew;
				VirtualProtect( slot, sizeof( DWORD ), dwOld, &dwOld );
			}
		}
	}
}

// the engine sizes its window for a video mode (AdjustWindowForMode, RcSetMode): that size, less the frame, is the
// game's new size; the window itself keeps covering the monitor
typedef BOOL ( WINAPI *RcSetWindowPos_t )( HWND, HWND, int, int, int, int, UINT );
static RcSetWindowPos_t	s_pfnRcSetWindowPos;
static int				s_iRcWantW, s_iRcWantH;
static void				RcMonitorRect( HWND hWnd, RECT *prc );

static BOOL WINAPI RcVirtSetWindowPos( HWND hWnd, HWND hAfter, int x, int y, int cx, int cy, UINT uFlags )
{
	if ( !g_iRcScaledFbo || hWnd != s_hRcWnd )
		return s_pfnRcSetWindowPos( hWnd, hAfter, x, y, cx, cy, uFlags );

	if ( !( uFlags & SWP_NOSIZE ) )
	{
		RECT frame = { 0, 0, 0, 0 };
		AdjustWindowRectEx( &frame, GetWindowLong( hWnd, GWL_STYLE ), FALSE, 0 );
		int w = cx - ( frame.right - frame.left ), h = cy - ( frame.bottom - frame.top );
		if ( w >= 64 && h >= 64 )
		{
			s_iRcWantW = w;
			s_iRcWantH = h;
		}
	}

	RcMonitorRect( hWnd, &s_rcRcMonitor );
	SetWindowLong( hWnd, GWL_STYLE, WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS );
	return s_pfnRcSetWindowPos( hWnd, HWND_TOP, s_rcRcMonitor.left, s_rcRcMonitor.top, s_rcRcMonitor.right - s_rcRcMonitor.left,
		s_rcRcMonitor.bottom - s_rcRcMonitor.top, ( uFlags & ~( SWP_NOSIZE | SWP_NOMOVE | SWP_NOZORDER ) ) | SWP_FRAMECHANGED );
}

// full screen (-fullscreen, Options or rc_vidmode mode 0) keeps the desktop's display mode as well: the mode the engine
// asks for only gives the game's size, which RcVirtSetWindowPos takes, and losing the focus no longer minimizes the
// window, so it can still be captured
typedef LONG ( WINAPI *RcCds_t )( DEVMODEA *, DWORD );
typedef BOOL ( WINAPI *RcShowWindow_t )( HWND, int );
static RcCds_t			s_pfnRcCds;
static RcShowWindow_t	s_pfnRcShowWindow;

static LONG WINAPI RcVirtChangeDisplaySettings( DEVMODEA *pdm, DWORD dwFlags )
{
	if ( g_iRcScaledFbo && pdm )
		return DISP_CHANGE_SUCCESSFUL;
	return s_pfnRcCds( pdm, dwFlags );
}

static BOOL WINAPI RcVirtShowWindow( HWND hWnd, int nCmd )
{
	if ( g_iRcScaledFbo && hWnd == s_hRcWnd && nCmd == SW_MINIMIZE )
		return TRUE;
	return s_pfnRcShowWindow( hWnd, nCmd );
}

static void RcHookEngineWindow( void )
{
	HMODULE hUser = GetModuleHandleA( "user32.dll" );
	HMODULE hEngine = GetModuleHandleA( "hw.dll" );
	s_pfnRcGetClientRect = (RcClientRect_t)GetProcAddress( hUser, "GetClientRect" );
	s_pfnRcClientToScreen = (RcPoint_t)GetProcAddress( hUser, "ClientToScreen" );
	s_pfnRcScreenToClient = (RcPoint_t)GetProcAddress( hUser, "ScreenToClient" );
	RcHookImport( hEngine, "GetClientRect", (void *)RcVirtGetClientRect );
	RcHookImport( hEngine, "ClientToScreen", (void *)RcVirtClientToScreen );
	RcHookImport( hEngine, "ScreenToClient", (void *)RcVirtScreenToClient );
	s_pfnRcSetWindowPos = (RcSetWindowPos_t)GetProcAddress( hUser, "SetWindowPos" );
	RcHookImport( hEngine, "SetWindowPos", (void *)RcVirtSetWindowPos );
	s_pfnRcCds = (RcCds_t)GetProcAddress( hUser, "ChangeDisplaySettingsA" );
	s_pfnRcShowWindow = (RcShowWindow_t)GetProcAddress( hUser, "ShowWindow" );
	RcHookImport( hEngine, "ChangeDisplaySettingsA", (void *)RcVirtChangeDisplaySettings );
	RcHookImport( hEngine, "ShowWindow", (void *)RcVirtShowWindow );
}

// the monitor the window is on (MonitorFromWindow is looked up, the VC6 headers lack it)
static void RcMonitorRect( HWND hWnd, RECT *prc )
{
	struct { DWORD cbSize; RECT rcMonitor, rcWork; DWORD dwFlags; } mi;
	typedef HANDLE ( WINAPI *FromWindow_t )( HWND, DWORD );
	typedef BOOL ( WINAPI *GetInfo_t )( HANDLE, void * );
	HMODULE hUser = GetModuleHandleA( "user32.dll" );
	FromWindow_t pfnFrom = (FromWindow_t)GetProcAddress( hUser, "MonitorFromWindow" );
	GetInfo_t pfnInfo = (GetInfo_t)GetProcAddress( hUser, "GetMonitorInfoA" );
	mi.cbSize = sizeof( mi );
	if ( pfnFrom && pfnInfo && pfnInfo( pfnFrom( hWnd, 2 /* MONITOR_DEFAULTTONEAREST */ ), &mi ) )
		*prc = mi.rcMonitor;
	else
		SetRect( prc, 0, 0, GetSystemMetrics( SM_CXSCREEN ), GetSystemMetrics( SM_CYSCREEN ) );
}

// a framebuffer of the game's size, colour and depth with stencil
static bool RcScaledMakeFbo( int w, int h )
{
	GLuint fb;
	if ( g_iRcScaledFbo )
	{
		fb = (GLuint)g_iRcScaledFbo;
		g_iRcScaledFbo = 0;
		s_rcgl.BindFramebuffer( GL_FRAMEBUFFER, 0 );
		s_rcgl.DeleteFramebuffers( 1, &fb );
		s_rcgl.DeleteRenderbuffers( 1, &s_uRcColor );
		s_rcgl.DeleteRenderbuffers( 1, &s_uRcDepth );
	}

	s_rcgl.GenRenderbuffers( 1, &s_uRcColor );
	s_rcgl.BindRenderbuffer( GL_RENDERBUFFER, s_uRcColor );
	s_rcgl.RenderbufferStorage( GL_RENDERBUFFER, GL_RGBA8, w, h );
	s_rcgl.GenRenderbuffers( 1, &s_uRcDepth );
	s_rcgl.BindRenderbuffer( GL_RENDERBUFFER, s_uRcDepth );
	s_rcgl.RenderbufferStorage( GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, w, h );
	s_rcgl.BindRenderbuffer( GL_RENDERBUFFER, 0 );

	s_rcgl.GenFramebuffers( 1, &fb );
	s_rcgl.BindFramebuffer( GL_FRAMEBUFFER, fb );
	s_rcgl.FramebufferRenderbuffer( GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, s_uRcColor );
	s_rcgl.FramebufferRenderbuffer( GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, s_uRcDepth );
	if ( s_rcgl.CheckFramebufferStatus( GL_FRAMEBUFFER ) != GL_FRAMEBUFFER_COMPLETE )
	{
		s_rcgl.BindFramebuffer( GL_FRAMEBUFFER, 0 );
		s_rcgl.DeleteFramebuffers( 1, &fb );
		return false;
	}

	(*orig_glDrawBuffer)( GL_COLOR_ATTACHMENT0 );
	(*orig_glReadBuffer)( GL_COLOR_ATTACHMENT0 );
	s_iRcW = w;
	s_iRcH = h;
	g_iRcScaledFbo = (int)fb;
	add_log( "rc_scaled: game framebuffer %d x %d", w, h );
	return true;
}

// the window over the whole monitor, without a frame
static void RcScaledCoverMonitor( void )
{
	RcMonitorRect( s_hRcWnd, &s_rcRcMonitor );
	SetWindowLong( s_hRcWnd, GWL_STYLE, WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS );
	SetWindowPos( s_hRcWnd, HWND_TOP, s_rcRcMonitor.left, s_rcRcMonitor.top, s_rcRcMonitor.right - s_rcRcMonitor.left,
		s_rcRcMonitor.bottom - s_rcRcMonitor.top, SWP_FRAMECHANGED | SWP_SHOWWINDOW );
}

// decides once, at the first swap with the game's context current
static void RcScaledStart( HDC hDC )
{
	const char *pszCmd = GetCommandLineA();
	s_iRcScaled = 0;
	if ( !strstr( pszCmd, "-rc_scaled" ) || strstr( pszCmd, " -vr" ) )
		return;
	s_bRcStretch = strstr( pszCmd, "-rc_scaled_stretch" ) != NULL;

	s_rcgl.GenFramebuffers = (RcGenFb_t)RcGL( "glGenFramebuffers", "glGenFramebuffersEXT" );
	s_rcgl.BindFramebuffer = (RcBindFb_t)RcGL( "glBindFramebuffer", "glBindFramebufferEXT" );
	s_rcgl.GenRenderbuffers = (RcGenFb_t)RcGL( "glGenRenderbuffers", "glGenRenderbuffersEXT" );
	s_rcgl.BindRenderbuffer = (RcBindFb_t)RcGL( "glBindRenderbuffer", "glBindRenderbufferEXT" );
	s_rcgl.FramebufferRenderbuffer = (RcFbRb_t)RcGL( "glFramebufferRenderbuffer", "glFramebufferRenderbufferEXT" );
	s_rcgl.RenderbufferStorage = (RcRbStorage_t)RcGL( "glRenderbufferStorage", "glRenderbufferStorageEXT" );
	s_rcgl.CheckFramebufferStatus = (RcFbStatus_t)RcGL( "glCheckFramebufferStatus", "glCheckFramebufferStatusEXT" );
	s_rcgl.BlitFramebuffer = (RcBlit_t)RcGL( "glBlitFramebuffer", "glBlitFramebufferEXT" );
	s_rcgl.DeleteFramebuffers = (RcDelFb_t)RcGL( "glDeleteFramebuffers", "glDeleteFramebuffersEXT" );
	s_rcgl.DeleteRenderbuffers = (RcDelFb_t)RcGL( "glDeleteRenderbuffers", "glDeleteRenderbuffersEXT" );
	if ( !s_rcgl.GenFramebuffers || !s_rcgl.BindFramebuffer || !s_rcgl.GenRenderbuffers || !s_rcgl.BindRenderbuffer ||
		!s_rcgl.FramebufferRenderbuffer || !s_rcgl.RenderbufferStorage || !s_rcgl.CheckFramebufferStatus ||
		!s_rcgl.BlitFramebuffer || !s_rcgl.DeleteFramebuffers || !s_rcgl.DeleteRenderbuffers )
		return;	// no framebuffer objects: the window stays as it is

	s_hRcWnd = WindowFromDC( hDC );
	RECT rc;
	if ( s_hRcWnd && GetClientRect( s_hRcWnd, &rc ) )
		add_log( "rc_scaled: first swap, window %d x %d", rc.right, rc.bottom );
	if ( !s_hRcWnd || !GetClientRect( s_hRcWnd, &rc ) || rc.right < 64 || rc.bottom < 64 )
		return;
	if ( !RcScaledMakeFbo( rc.right, rc.bottom ) )
		return;

	s_pfnRcWndProc = (WNDPROC)SetWindowLong( s_hRcWnd, GWL_WNDPROC, (LONG)RcScaledWndProc );

	// the engine started in full screen and set its display mode before it loaded this module: the desktop's again
	DEVMODEA dmCur, dmReg;
	memset( &dmCur, 0, sizeof( dmCur ) );
	memset( &dmReg, 0, sizeof( dmReg ) );
	dmCur.dmSize = dmReg.dmSize = sizeof( DEVMODEA );
	if ( EnumDisplaySettingsA( NULL, ENUM_CURRENT_SETTINGS, &dmCur ) && EnumDisplaySettingsA( NULL, ENUM_REGISTRY_SETTINGS, &dmReg ) &&
		( dmCur.dmPelsWidth != dmReg.dmPelsWidth || dmCur.dmPelsHeight != dmReg.dmPelsHeight ) )
	{
		ChangeDisplaySettingsA( NULL, 0 );
		add_log( "rc_scaled: display mode %d x %d, the desktop's %d x %d again", dmCur.dmPelsWidth, dmCur.dmPelsHeight, dmReg.dmPelsWidth, dmReg.dmPelsHeight );
	}

	RcScaledCoverMonitor();
	RcHookEngineWindow();
	s_iRcScaled = 1;
}

// the game's picture to the window, then the game's framebuffer bound again
static void RcScaledPresent( HDC hDC )
{
	RECT rc;
	GetClientRect( s_hRcWnd, &rc );	// this module's import, not the one pointed at RcVirtGetClientRect
	int ww = rc.right, wh = rc.bottom;

	// a video mode change asked for another size (RcVirtSetWindowPos)
	if ( s_iRcWantW && ( s_iRcWantW != s_iRcW || s_iRcWantH != s_iRcH ) )
		RcScaledMakeFbo( s_iRcWantW, s_iRcWantH );

	// the window was sized again some other way: that is the game's new size
	if ( ww != s_rcRcMonitor.right - s_rcRcMonitor.left || wh != s_rcRcMonitor.bottom - s_rcRcMonitor.top )
	{
		if ( ww >= 64 && wh >= 64 && ( ww != s_iRcW || wh != s_iRcH ) )
			RcScaledMakeFbo( ww, wh );
		RcScaledCoverMonitor();
		GetClientRect( s_hRcWnd, &rc );
		ww = rc.right;
		wh = rc.bottom;
	}

	if ( s_bRcStretch )
	{
		s_iRcDx = s_iRcDy = 0;
		s_iRcDw = ww;
		s_iRcDh = wh;
	}
	else if ( ww * s_iRcH > wh * s_iRcW )	// the window is wider: bars at the sides
	{
		s_iRcDh = wh;
		s_iRcDw = s_iRcW * wh / s_iRcH;
		s_iRcDx = ( ww - s_iRcDw ) / 2;
		s_iRcDy = 0;
	}
	else
	{
		s_iRcDw = ww;
		s_iRcDh = s_iRcH * ww / s_iRcW;
		s_iRcDx = 0;
		s_iRcDy = ( wh - s_iRcDh ) / 2;
	}
	if ( s_iRcDw < 1 ) s_iRcDw = 1;
	if ( s_iRcDh < 1 ) s_iRcDh = 1;

	GLboolean bScissor = (*orig_glIsEnabled)( GL_SCISSOR_TEST );
	GLboolean mask[4];
	GLfloat clear[4];
	(*orig_glGetBooleanv)( GL_COLOR_WRITEMASK, mask );
	(*orig_glGetFloatv)( GL_COLOR_CLEAR_VALUE, clear );

	s_rcgl.BindFramebuffer( GL_READ_FRAMEBUFFER, (GLuint)g_iRcScaledFbo );
	s_rcgl.BindFramebuffer( GL_DRAW_FRAMEBUFFER, 0 );
	(*orig_glDisable)( GL_SCISSOR_TEST );
	(*orig_glColorMask)( GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE );
	if ( s_iRcDw != ww || s_iRcDh != wh )	// black bars only where the picture leaves room
	{
		(*orig_glClearColor)( 0, 0, 0, 1 );
		(*orig_glClear)( GL_COLOR_BUFFER_BIT );
	}
	s_rcgl.BlitFramebuffer( 0, 0, s_iRcW, s_iRcH, s_iRcDx, wh - s_iRcDy - s_iRcDh, s_iRcDx + s_iRcDw, wh - s_iRcDy,
		GL_COLOR_BUFFER_BIT, GL_LINEAR );

	(*orig_wglSwapBuffers)( hDC );

	s_rcgl.BindFramebuffer( GL_FRAMEBUFFER, (GLuint)g_iRcScaledFbo );
	(*orig_glClearColor)( clear[0], clear[1], clear[2], clear[3] );
	(*orig_glColorMask)( mask[0], mask[1], mask[2], mask[3] );
	if ( bScissor )
		(*orig_glEnable)( GL_SCISSOR_TEST );
}

PROC sys_wglGetProcAddress(LPCSTR ProcName)
{
	// ReCoF (B599): a bind of the window's framebuffer binds the game's while scaled fullscreen draws
	if ( !strcmp( ProcName, "glBindFramebuffer" ) || !strcmp( ProcName, "glBindFramebufferEXT" ) )
	{
		PROC p = orig_wglGetProcAddress( ProcName );
		if ( !p )
			return p;
		if ( !s_rcgl.BindFramebuffer )
			s_rcgl.BindFramebuffer = (RcBindFb_t)p;
		return (FARPROC)sys_RcBindFramebuffer;
	}

	if (!strcmp(ProcName,"glMultiTexCoord2fARB"))
	{
		orig_glMultiTexCoord2fARB=(func_glMultiTexCoord2fARB_t)orig_wglGetProcAddress(ProcName);
		return (FARPROC)sys_glMultiTexCoord2fARB;
	}
	else if (!strcmp(ProcName,"glBindTextureEXT"))
	{
		orig_BindTextureEXT=(func_BindTextureEXT_t)orig_wglGetProcAddress(ProcName);
		return (FARPROC)sys_BindTextureEXT;
	}
	else if(!strcmp(ProcName,"glActiveTextureARB"))
	{
		orig_glActiveTextureARB=(func_glActiveTextureARB_t)orig_wglGetProcAddress(ProcName);
		return (FARPROC)sys_glActiveTextureARB;
	}
	return orig_wglGetProcAddress(ProcName);
}

// ReCoF (B347): the time each buffer swap takes in the driver, for the client's perf log (rc_prof.cpp), which tells a
// frame that waited in the swap (the driver, the compositor or a full queue) from one that waited elsewhere
static LARGE_INTEGER	s_liRcSwapFreq;
static double			s_flRcSwapLast, s_flRcSwapTotal;
static int				s_iRcSwaps;

void sys_wglSwapBuffers(HDC hDC)
{
	if ( s_pfnRcVrSwap )
		s_pfnRcVrSwap( hDC );	// ReCoF VR

	LARGE_INTEGER a, b;

	if ( s_iRcScaled < 0 )
		RcScaledStart( hDC );	// ReCoF (B599)

	QueryPerformanceCounter( &a );
	if ( g_iRcScaledFbo )
		RcScaledPresent( hDC );
	else
		(*orig_wglSwapBuffers) (hDC);
	QueryPerformanceCounter( &b );
	if ( !s_liRcSwapFreq.QuadPart )
		QueryPerformanceFrequency( &s_liRcSwapFreq );
	s_flRcSwapLast = (double)( b.QuadPart - a.QuadPart ) * 1000.0 / (double)s_liRcSwapFreq.QuadPart;
	s_flRcSwapTotal += s_flRcSwapLast;
	s_iRcSwaps++;
}

// ReCoF (B347): exported as RcSwapTimes: the last swap's ms, the ms of all swaps so far and their number
void sys_RcSwapTimes( double *pflLast, double *pflTotal, int *piSwaps )
{
	*pflLast = s_flRcSwapLast;
	*pflTotal = s_flRcSwapTotal;
	*piSwaps = s_iRcSwaps;
}



void __cdecl add_log (const char * fmt, ...);


#pragma warning(disable:4100)
BOOL __stdcall DllMain (HINSTANCE hinstDll, DWORD fdwReason, LPVOID lpvReserved)
{
	switch(fdwReason)
	{
		case DLL_PROCESS_ATTACH:
			DisableThreadLibraryCalls (hOriginalDll);
		//	add_log("opengl32 loaded\n");
			return Init();

		case DLL_PROCESS_DETACH:
			if ( hOriginalDll != NULL )
			{
				FreeLibrary(hOriginalDll);
				hOriginalDll = NULL;
			}
			break;
	}
	return TRUE;
}
#pragma warning(default:4100)


void __cdecl add_log (const char * fmt, ...)
{
	va_list va_alist;
	char logbuf[256] = "";
    FILE * fp;
   
	va_start (va_alist, fmt);
	_vsnprintf (logbuf+strlen(logbuf), sizeof(logbuf) - strlen(logbuf), fmt, va_alist);
	va_end (va_alist);

	if ( (fp = fopen ("opengl32.log", "ab")) != NULL )
	{
		fprintf ( fp, "%s\n", logbuf );
		fclose (fp);
	}
}