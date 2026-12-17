// ReCoF (B405): the main menu in the modern look. Cry of Fear's picture menu (eleven picture rows under the logo) is
// hidden and a short text list under a wordmark takes its place, in the look of ReCoF's other screens (rc_ui.h):
// New Game, Load Game, Co-op, Custom Campaign, Extras (Unlockables, Bonus Content, Language), Options, Quit.
// B497: the Multiplayer page (Find Servers, Host Server) went into the Co-op lobby. Every entry runs what the picture row ran (CGameMenu::ActionSignal).
// B410: only with rc_menu_text 1; Cry of Fear's picture menu is the default (the user's choice).
#include "hud.h"
#include "cl_util.h"
#include "vgui_TeamFortressViewport.h"
#include "GameMenu_guess.h"
#include "..\game_shared\vgui_checkbutton2.h"
#include "rc_ui.h"
#include "rc_vgui1.h"
#include "..\game_shared\vgui_loadtga.h"

void RcCoopMenu_Open( void );
void RcCoopMenu_Show( bool bShow );
void RcAchMenu_Show( bool bShow );	// B564, rc_achieve.cpp
void RcAchMenu_Open( void );

#define RC_CMD_COOP		-1
#define RC_CMD_EXTRAS	-3
#define RC_CMD_BACK		-4
#define RC_CMD_ACH		-5	// B564

struct RcMainItem_t
{
	const char	*text;
	int			cmd;	// above 0 the picture menu's command (CGameMenu::ActionSignal), below 0 ReCoF's
};

static const RcMainItem_t s_RcMainPage[] =
{
	{ "New Game", 1 }, { "Load Game", 2 }, { "Co-op (Beta)", RC_CMD_COOP }, { "Custom Campaign", 3 },	// B541: (Beta)
	{ "Extras", RC_CMD_EXTRAS }, { "Options", 5 }, { "Quit", 10 },
};
static const RcMainItem_t s_RcExtrasPage[] =
{
	{ "Unlockables", 7 }, { "Achievements", RC_CMD_ACH }, { "Bonus Content", 8 }, { "Language", 6 }, { "Back", RC_CMD_BACK },	// B564
};

#define RC_MAIN_ITEMS	( sizeof( s_RcMainPage ) / sizeof( s_RcMainPage[0] ) )

// B598: the main menu's logo says RECOMPILED under Cry of Fear's own picture (gfx/vgui/menu_logo.tga, read from the
// game as before): the two are put together in memory, so the logo moves, scales and flickers as one. The word is the
// project's own art (its logo without background), RC_RECOMP_W x RC_RECOMP_H alpha values, top row first
#define RC_RECOMP_W		221
#define RC_RECOMP_H		18
#define RC_RECOMP_TOP	75	// its first row, from the top of the picture (the letters above end at row 55)

static const unsigned char s_ucRcRecompiled[RC_RECOMP_W * RC_RECOMP_H] =
{
	1, 1, 1, 2, 3, 4, 5, 6, 7, 9, 10, 12, 14, 16, 19, 21, 24, 27, 30, 33, 36, 40, 43, 46,
	49, 52, 50, 156, 186, 184, 185, 185, 185, 185, 185, 185, 176, 154, 119, 81, 79, 86, 85, 87, 84, 102, 186, 187,
	186, 186, 186, 186, 187, 187, 187, 188, 188, 187, 189, 123, 82, 89, 87, 87, 86, 76, 106, 161, 210, 243, 255, 254,
	233, 193, 140, 82, 70, 79, 76, 76, 75, 74, 76, 69, 68, 118, 177, 222, 249, 255, 250, 224, 177, 115, 60, 57,
	64, 61, 60, 62, 50, 113, 191, 190, 169, 55, 55, 54, 54, 54, 55, 56, 57, 61, 52, 110, 186, 187, 162, 62,
	66, 66, 65, 165, 186, 185, 185, 185, 185, 185, 185, 177, 152, 111, 65, 59, 65, 62, 63, 51, 124, 186, 165, 57,
	54, 56, 44, 124, 186, 162, 54, 55, 57, 58, 60, 62, 64, 66, 67, 70, 65, 98, 186, 186, 185, 184, 184, 184,
	184, 184, 184, 184, 184, 184, 184, 112, 84, 84, 103, 186, 186, 185, 185, 185, 185, 180, 163, 133, 93, 53, 41, 50,
	44, 40, 37, 34, 31, 28, 25, 21, 18, 16, 13, 11, 9, 8, 7, 5, 5, 4, 3, 2, 2, 1, 1, 0,
	0, 0, 0, 0, 0, 1, 1, 2, 3, 4, 6, 8, 9, 11, 13, 16, 19, 22, 25, 29, 33, 38, 42, 47,
	52, 57, 63, 68, 73, 78, 84, 82, 225, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 226, 148, 130, 139,
	139, 135, 157, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 182, 126, 135, 133, 131, 123, 190, 250,
	255, 255, 252, 241, 244, 255, 255, 255, 231, 148, 110, 120, 117, 116, 118, 108, 127, 212, 255, 255, 255, 246, 238, 245,
	255, 255, 255, 212, 118, 89, 98, 94, 97, 81, 164, 255, 255, 255, 123, 79, 88, 86, 87, 88, 89, 90, 94, 86,
	213, 255, 255, 233, 101, 106, 107, 106, 238, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 220, 125, 98, 104, 103,
	87, 183, 255, 237, 92, 87, 90, 72, 181, 255, 234, 83, 85, 86, 88, 90, 93, 95, 98, 101, 105, 98, 145, 255,
	255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 172, 133, 134, 159, 255, 255, 255, 255, 255, 255, 255, 255,
	255, 255, 217, 139, 75, 81, 76, 70, 65, 60, 55, 49, 44, 39, 34, 30, 26, 22, 19, 16, 14, 11, 9, 8,
	6, 5, 4, 3, 2, 1, 0, 0, 0, 0, 1, 1, 1, 2, 2, 3, 3, 4, 5, 6, 8, 10, 12, 14,
	16, 17, 20, 22, 24, 27, 30, 32, 36, 38, 41, 45, 40, 202, 253, 188, 77, 92, 90, 91, 92, 94, 108, 160,
	245, 255, 237, 86, 68, 74, 65, 96, 249, 253, 146, 91, 103, 100, 100, 100, 100, 100, 100, 100, 101, 80, 68, 71,
	72, 65, 194, 255, 255, 199, 115, 86, 80, 82, 97, 150, 239, 255, 250, 119, 73, 85, 85, 77, 107, 239, 255, 249,
	169, 110, 92, 87, 91, 109, 167, 248, 255, 242, 108, 72, 81, 82, 67, 151, 253, 239, 255, 185, 64, 79, 76, 76,
	76, 76, 77, 70, 101, 250, 245, 253, 218, 75, 80, 79, 77, 219, 253, 188, 99, 112, 109, 109, 110, 121, 166, 244,
	255, 237, 90, 72, 78, 61, 164, 253, 222, 70, 66, 69, 50, 164, 253, 218, 59, 59, 58, 56, 56, 55, 55, 55,
	54, 56, 45, 100, 253, 252, 125, 85, 93, 91, 91, 91, 92, 93, 93, 94, 95, 73, 66, 59, 99, 253, 253, 133,
	83, 93, 91, 96, 116, 162, 233, 255, 255, 173, 43, 49, 46, 43, 40, 37, 34, 32, 29, 27, 24, 22, 19, 17,
	14, 12, 10, 8, 7, 5, 5, 4, 3, 3, 2, 1, 1, 0, 0, 1, 1, 1, 2, 2, 2, 2, 3, 3,
	4, 6, 7, 8, 9, 10, 12, 13, 14, 16, 17, 19, 21, 22, 24, 26, 29, 22, 199, 255, 167, 14, 34, 31,
	33, 34, 35, 36, 27, 99, 246, 255, 148, 29, 48, 35, 72, 250, 255, 101, 23, 39, 35, 35, 35, 35, 34, 34,
	35, 35, 39, 42, 46, 30, 134, 255, 255, 160, 41, 43, 50, 52, 53, 52, 43, 84, 229, 255, 239, 70, 61, 63,
	62, 216, 255, 239, 105, 51, 61, 66, 67, 67, 63, 55, 106, 238, 255, 224, 71, 69, 74, 58, 146, 255, 206, 238,
	244, 83, 69, 73, 72, 72, 72, 74, 57, 159, 255, 203, 255, 218, 65, 69, 68, 65, 219, 255, 167, 45, 62, 59,
	58, 58, 57, 48, 109, 245, 255, 160, 48, 68, 47, 160, 255, 223, 59, 55, 59, 40, 161, 255, 219, 50, 49, 48,
	46, 44, 43, 42, 40, 39, 40, 26, 85, 255, 255, 73, 16, 28, 25, 25, 24, 24, 25, 25, 26, 27, 33, 37,
	27, 74, 255, 255, 87, 18, 32, 29, 29, 26, 24, 47, 164, 255, 255, 146, 17, 32, 28, 27, 25, 23, 21, 20,
	18, 17, 16, 15, 13, 12, 10, 8, 7, 5, 4, 4, 3, 3, 2, 2, 1, 1, 1, 0, 1, 1, 1, 2,
	2, 2, 2, 3, 3, 4, 6, 7, 8, 10, 11, 12, 14, 15, 17, 18, 20, 22, 24, 26, 28, 31, 24, 199,
	255, 171, 25, 44, 42, 43, 44, 45, 47, 51, 31, 191, 254, 200, 39, 50, 40, 75, 250, 255, 109, 35, 50, 46,
	46, 46, 45, 45, 44, 44, 44, 42, 42, 38, 55, 238, 254, 192, 29, 44, 47, 46, 46, 46, 48, 53, 31, 103,
	221, 165, 68, 51, 40, 133, 255, 253, 115, 38, 61, 59, 60, 61, 62, 64, 68, 47, 119, 253, 255, 147, 54, 74,
	56, 144, 255, 184, 186, 255, 140, 61, 76, 74, 74, 74, 73, 73, 231, 249, 158, 255, 217, 67, 71, 70, 67, 219,
	255, 171, 56, 72, 68, 68, 68, 68, 70, 50, 192, 254, 209, 56, 67, 48, 160, 255, 222, 60, 56, 60, 41, 161,
	255, 219, 51, 51, 50, 48, 46, 46, 45, 44, 42, 43, 30, 89, 255, 255, 84, 30, 42, 39, 38, 38, 37, 37,
	38, 38, 39, 38, 40, 29, 76, 255, 255, 94, 27, 41, 38, 38, 39, 39, 32, 17, 165, 255, 253, 71, 21, 30,
	26, 24, 23, 21, 19, 18, 17, 15, 14, 13, 11, 10, 8, 7, 5, 4, 3, 3, 3, 2, 2, 2, 1, 1,
	0, 1, 1, 1, 2, 2, 2, 2, 3, 3, 4, 6, 7, 8, 10, 11, 12, 14, 15, 17, 18, 19, 21, 23,
	25, 27, 30, 23, 199, 255, 170, 23, 42, 40, 41, 42, 43, 44, 49, 34, 169, 255, 208, 42, 49, 40, 75, 250,
	255, 109, 34, 49, 46, 45, 44, 44, 43, 42, 41, 39, 36, 39, 20, 116, 255, 252, 79, 22, 36, 32, 32, 32,
	32, 33, 33, 34, 33, 38, 20, 33, 39, 30, 202, 254, 202, 31, 45, 45, 46, 49, 50, 52, 54, 55, 59, 48,
	203, 254, 214, 61, 69, 54, 143, 255, 185, 127, 255, 210, 67, 76, 74, 74, 76, 64, 120, 255, 201, 128, 255, 215,
	67, 72, 70, 67, 219, 255, 171, 54, 70, 66, 66, 66, 65, 68, 52, 167, 255, 219, 62, 65, 48, 160, 255, 222,
	59, 56, 60, 41, 161, 255, 219, 51, 51, 50, 48, 46, 45, 44, 44, 42, 43, 30, 88, 255, 255, 84, 30, 41,
	38, 38, 38, 37, 37, 37, 37, 37, 36, 39, 28, 75, 255, 255, 92, 24, 38, 35, 35, 35, 34, 36, 30, 42,
	232, 255, 161, 12, 30, 25, 23, 22, 20, 19, 17, 16, 15, 14, 13, 11, 10, 8, 7, 6, 4, 3, 3, 3,
	2, 2, 2, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 4, 6, 7, 8, 10, 11, 12, 14, 15,
	17, 18, 20, 22, 24, 26, 28, 31, 23, 199, 255, 171, 25, 44, 42, 43, 44, 45, 46, 46, 34, 206, 254, 187,
	32, 48, 36, 73, 250, 255, 99, 19, 34, 31, 30, 30, 29, 28, 27, 26, 29, 33, 34, 16, 169, 254, 216, 30,
	30, 30, 30, 30, 31, 31, 31, 31, 32, 32, 31, 36, 36, 30, 56, 241, 255, 134, 25, 45, 43, 46, 48, 50,
	51, 53, 54, 59, 43, 139, 255, 247, 87, 63, 55, 143, 255, 197, 74, 242, 254, 107, 67, 77, 75, 78, 63, 188,
	255, 133, 123, 255, 215, 68, 72, 71, 68, 219, 255, 171, 55, 71, 67, 67, 67, 66, 71, 50, 185, 254, 209, 56,
	66, 47, 160, 255, 222, 59, 56, 60, 40, 161, 255, 219, 50, 50, 49, 46, 44, 43, 42, 41, 38, 39, 26, 85,
	255, 255, 72, 14, 26, 23, 23, 22, 22, 22, 22, 22, 27, 32, 34, 23, 72, 255, 255, 89, 20, 35, 32, 32,
	32, 32, 32, 36, 15, 164, 255, 215, 27, 25, 25, 23, 21, 20, 18, 17, 16, 15, 14, 13, 11, 10, 9, 7,
	6, 5, 3, 3, 3, 2, 2, 2, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 4, 5, 7, 8,
	9, 10, 12, 13, 14, 15, 17, 19, 21, 23, 25, 27, 30, 23, 200, 255, 167, 15, 35, 34, 36, 39, 41, 42,
	39, 131, 251, 255, 128, 45, 62, 52, 87, 251, 255, 145, 89, 100, 97, 97, 96, 96, 95, 93, 93, 75, 47, 51,
	41, 201, 255, 185, 32, 45, 41, 40, 39, 38, 37, 37, 37, 36, 35, 35, 35, 38, 27, 82, 255, 255, 97, 28,
	44, 43, 45, 47, 49, 50, 52, 53, 57, 47, 105, 255, 255, 111, 58, 55, 143, 255, 202, 50, 180, 255, 172, 62,
	78, 76, 71, 90, 246, 247, 76, 131, 255, 215, 68, 72, 71, 68, 219, 255, 170, 51, 67, 64, 63, 63, 62, 49,
	86, 238, 255, 163, 49, 68, 48, 160, 255, 222, 61, 57, 62, 44, 162, 255, 220, 56, 57, 56, 56, 54, 54, 54,
	54, 53, 54, 43, 98, 255, 255, 126, 85, 93, 91, 91, 90, 90, 90, 90, 90, 69, 47, 52, 40, 85, 255, 255,
	99, 33, 46, 42, 41, 40, 39, 38, 40, 20, 122, 255, 239, 48, 22, 27, 24, 22, 20, 19, 17, 16, 15, 14,
	13, 11, 10, 9, 7, 6, 5, 4, 3, 3, 2, 2, 2, 1, 1, 1, 1, 1, 1, 2, 3, 3, 4, 5,
	6, 7, 9, 11, 13, 15, 17, 19, 22, 24, 27, 30, 34, 37, 41, 45, 48, 53, 49, 207, 255, 200, 107, 121,
	121, 124, 127, 132, 149, 201, 255, 255, 214, 106, 113, 116, 112, 138, 253, 255, 255, 255, 255, 255, 255, 255, 255, 255,
	255, 255, 207, 91, 102, 94, 223, 255, 185, 70, 80, 72, 69, 64, 61, 58, 54, 52, 49, 46, 44, 43, 45, 30,
	97, 255, 255, 84, 32, 44, 43, 44, 46, 48, 50, 51, 53, 56, 49, 93, 254, 255, 123, 57, 56, 143, 255, 202,
	55, 114, 255, 236, 83, 75, 81, 65, 148, 255, 190, 55, 140, 255, 217, 74, 78, 77, 74, 220, 255, 178, 71, 85,
	82, 82, 82, 89, 126, 224, 255, 240, 87, 66, 74, 57, 164, 255, 224, 71, 68, 73, 58, 169, 255, 223, 75, 78,
	80, 82, 84, 86, 89, 91, 93, 97, 90, 135, 255, 254, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 186, 87,
	103, 89, 122, 255, 255, 127, 70, 76, 71, 66, 62, 59, 55, 54, 35, 113, 255, 248, 64, 26, 32, 27, 24, 22,
	20, 18, 16, 15, 14, 13, 11, 10, 9, 7, 6, 5, 4, 3, 3, 2, 2, 2, 1, 1, 1, 1, 1, 2,
	3, 4, 7, 8, 9, 11, 13, 16, 19, 22, 25, 29, 33, 37, 42, 47, 52, 57, 62, 67, 71, 76, 81, 78,
	216, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 244, 183, 112, 112, 113, 113, 106, 130, 252, 255, 205, 179, 183,
	181, 180, 179, 178, 177, 175, 176, 135, 69, 75, 68, 217, 255, 178, 47, 59, 54, 51, 50, 48, 46, 44, 43, 41,
	40, 39, 39, 41, 27, 95, 255, 255, 84, 31, 44, 43, 44, 46, 48, 50, 51, 53, 56, 48, 94, 254, 255, 123,
	58, 58, 144, 255, 201, 69, 77, 219, 255, 141, 76, 92, 86, 219, 255, 138, 81, 155, 255, 222, 103, 108, 108, 107,
	229, 255, 252, 251, 251, 251, 251, 251, 255, 255, 255, 234, 132, 93, 100, 99, 83, 175, 255, 227, 85, 81, 83, 65,
	171, 255, 222, 71, 71, 71, 71, 71, 71, 71, 72, 72, 74, 63, 114, 255, 254, 190, 170, 174, 173, 173, 173, 173,
	173, 171, 173, 120, 64, 74, 62, 101, 255, 255, 111, 49, 59, 55, 52, 49, 47, 45, 46, 27, 111, 255, 247, 59,
	23, 29, 25, 23, 21, 19, 18, 16, 15, 14, 13, 11, 10, 9, 7, 6, 5, 4, 3, 3, 2, 2, 2, 1,
	1, 1, 1, 1, 2, 3, 3, 4, 5, 6, 7, 9, 11, 13, 15, 17, 20, 22, 25, 28, 31, 35, 38, 40,
	43, 45, 48, 51, 45, 206, 255, 216, 150, 158, 157, 159, 153, 226, 252, 209, 70, 55, 60, 60, 57, 57, 47, 81,
	250, 255, 103, 23, 37, 32, 31, 29, 27, 26, 24, 23, 26, 32, 32, 22, 195, 255, 184, 17, 30, 28, 28, 29,
	29, 30, 31, 31, 31, 31, 34, 34, 35, 25, 77, 254, 255, 101, 27, 44, 42, 44, 46, 48, 50, 51, 53, 57,
	46, 107, 255, 255, 109, 60, 58, 144, 255, 201, 70, 67, 151, 255, 206, 78, 80, 119, 255, 228, 93, 82, 149, 255,
	220, 92, 97, 96, 94, 226, 255, 241, 224, 226, 225, 225, 225, 218, 193, 150, 92, 78, 84, 80, 81, 63, 167, 255,
	224, 68, 63, 65, 45, 163, 255, 219, 51, 49, 48, 46, 45, 43, 41, 39, 38, 38, 24, 84, 255, 255, 70, 12,
	24, 21, 21, 20, 20, 20, 20, 20, 25, 32, 33, 22, 71, 255, 255, 89, 19, 35, 32, 32, 31, 31, 31, 35,
	15, 130, 255, 233, 40, 22, 25, 23, 21, 19, 18, 17, 16, 15, 14, 13, 11, 10, 9, 7, 6, 5, 4, 3,
	3, 2, 2, 2, 1, 1, 1, 1, 1, 1, 2, 2, 2, 3, 3, 4, 5, 6, 7, 9, 10, 11, 13, 14,
	15, 17, 20, 21, 23, 25, 27, 29, 32, 25, 199, 255, 166, 10, 30, 28, 31, 19, 98, 254, 249, 107, 33, 49,
	44, 44, 46, 36, 73, 250, 255, 106, 30, 45, 42, 41, 41, 40, 39, 38, 38, 36, 34, 37, 18, 164, 254, 226,
	37, 30, 32, 31, 31, 32, 32, 32, 32, 32, 34, 22, 27, 36, 31, 51, 237, 255, 143, 24, 45, 43, 44, 46,
	48, 50, 51, 53, 58, 43, 141, 255, 244, 83, 64, 55, 143, 255, 200, 64, 70, 89, 245, 251, 104, 55, 174, 255,
	156, 61, 61, 132, 255, 214, 61, 64, 61, 58, 217, 255, 165, 40, 55, 50, 49, 49, 46, 39, 36, 44, 48, 45,
	44, 47, 29, 152, 255, 220, 44, 41, 47, 29, 156, 255, 217, 43, 43, 43, 43, 42, 41, 41, 40, 40, 41, 28,
	87, 255, 255, 84, 30, 41, 38, 38, 38, 37, 37, 37, 37, 37, 36, 38, 28, 75, 255, 255, 92, 23, 38, 35,
	34, 34, 34, 33, 36, 19, 183, 254, 202, 21, 27, 25, 23, 21, 20, 18, 17, 16, 15, 14, 13, 11, 10, 8,
	7, 6, 5, 3, 3, 3, 2, 2, 2, 1, 1, 1, 1, 1, 1, 2, 2, 2, 3, 3, 4, 5, 7, 8,
	9, 11, 12, 13, 15, 16, 19, 21, 23, 25, 27, 29, 31, 34, 27, 200, 255, 172, 30, 48, 46, 47, 51, 31,
	170, 255, 236, 62, 43, 49, 46, 48, 38, 74, 250, 255, 106, 30, 45, 41, 41, 40, 39, 39, 37, 37, 36, 35,
	38, 21, 109, 255, 255, 98, 20, 38, 34, 35, 35, 35, 36, 36, 39, 28, 98, 65, 32, 42, 30, 195, 254, 213,
	39, 46, 47, 48, 49, 51, 52, 54, 55, 60, 49, 203, 254, 206, 58, 71, 55, 143, 255, 200, 63, 77, 62, 186,
	255, 160, 68, 240, 251, 94, 69, 60, 132, 255, 214, 62, 65, 62, 59, 217, 255, 165, 40, 56, 51, 50, 49, 48,
	50, 49, 48, 47, 46, 45, 48, 30, 152, 255, 220, 45, 42, 48, 29, 156, 255, 217, 43, 43, 43, 43, 42, 41,
	41, 40, 39, 40, 27, 86, 255, 255, 81, 27, 38, 36, 35, 35, 34, 34, 34, 35, 35, 36, 38, 27, 74, 255,
	255, 92, 23, 38, 35, 35, 34, 34, 37, 25, 60, 244, 255, 138, 11, 30, 25, 23, 22, 20, 19, 17, 16, 15,
	14, 13, 11, 10, 8, 7, 5, 4, 3, 3, 3, 2, 2, 2, 1, 1, 1, 1, 1, 1, 2, 2, 2, 3,
	3, 4, 5, 7, 8, 9, 11, 12, 13, 15, 16, 18, 20, 22, 24, 26, 28, 30, 33, 26, 200, 255, 171, 26,
	45, 42, 44, 46, 43, 56, 230, 255, 186, 35, 50, 47, 48, 39, 75, 250, 255, 109, 34, 49, 46, 46, 45, 45,
	44, 44, 43, 43, 44, 43, 41, 52, 233, 254, 214, 43, 42, 51, 49, 49, 50, 52, 56, 38, 87, 254, 249, 99,
	49, 45, 123, 255, 255, 134, 39, 64, 61, 61, 61, 62, 64, 68, 48, 118, 252, 255, 134, 56, 75, 57, 145, 255,
	200, 64, 77, 64, 118, 255, 207, 121, 255, 198, 62, 75, 57, 132, 255, 214, 61, 64, 62, 58, 217, 255, 165, 41,
	56, 52, 50, 49, 48, 47, 47, 47, 47, 46, 45, 48, 30, 152, 255, 220, 46, 43, 49, 30, 156, 255, 217, 46,
	46, 46, 46, 45, 44, 44, 43, 41, 41, 28, 87, 255, 255, 83, 30, 41, 39, 38, 38, 38, 37, 38, 38, 39,
	39, 40, 30, 76, 255, 255, 94, 27, 42, 39, 38, 39, 40, 31, 23, 188, 255, 243, 52, 24, 29, 26, 24, 23,
	21, 19, 18, 17, 15, 14, 13, 11, 10, 8, 7, 5, 4, 3, 3, 3, 2, 2, 1, 1, 1, 0, 1, 1,
	1, 2, 2, 2, 2, 3, 4, 5, 6, 8, 9, 10, 12, 13, 14, 16, 17, 19, 21, 23, 25, 27, 29, 32,
	25, 200, 255, 171, 24, 43, 41, 42, 43, 48, 32, 110, 254, 255, 122, 32, 48, 45, 36, 72, 250, 255, 100, 22,
	38, 35, 34, 34, 34, 33, 34, 33, 34, 35, 42, 46, 30, 125, 255, 255, 186, 51, 40, 49, 52, 53, 51, 43,
	86, 228, 255, 217, 67, 60, 63, 57, 208, 255, 245, 116, 49, 59, 63, 64, 64, 61, 53, 101, 235, 255, 210, 65,
	70, 74, 58, 145, 255, 200, 64, 75, 73, 72, 228, 246, 205, 255, 128, 59, 74, 56, 131, 255, 214, 60, 63, 61,
	57, 217, 255, 165, 39, 55, 50, 49, 48, 47, 46, 46, 46, 45, 45, 44, 47, 28, 151, 255, 220, 43, 39, 45,
	26, 154, 255, 215, 32, 32, 32, 32, 31, 30, 30, 29, 29, 35, 21, 82, 255, 255, 73, 16, 28, 25, 25, 24,
	24, 25, 25, 26, 27, 29, 37, 26, 74, 255, 255, 87, 17, 32, 29, 29, 27, 23, 48, 178, 255, 255, 122, 16,
	32, 27, 26, 24, 23, 21, 20, 18, 17, 16, 14, 13, 12, 10, 8, 7, 5, 4, 3, 3, 3, 2, 2, 1,
	1, 1, 0, 1, 1, 1, 2, 2, 2, 2, 3, 3, 5, 6, 7, 9, 10, 12, 13, 14, 16, 17, 19, 21,
	23, 25, 27, 29, 33, 26, 198, 253, 170, 28, 47, 45, 47, 49, 50, 55, 42, 188, 255, 236, 73, 53, 63, 54,
	88, 248, 253, 144, 89, 100, 98, 99, 99, 98, 99, 99, 99, 101, 95, 69, 70, 73, 63, 187, 255, 255, 217, 128,
	90, 83, 83, 98, 153, 243, 255, 238, 103, 73, 84, 83, 77, 100, 235, 255, 253, 174, 109, 88, 83, 87, 105, 162,
	247, 255, 233, 95, 73, 79, 80, 65, 148, 253, 200, 66, 76, 77, 60, 157, 255, 254, 234, 75, 66, 70, 53, 129,
	253, 211, 57, 61, 58, 55, 214, 253, 163, 39, 55, 50, 50, 49, 49, 49, 49, 49, 50, 50, 50, 54, 38, 155,
	253, 220, 56, 54, 60, 44, 162, 253, 224, 95, 95, 95, 95, 94, 94, 94, 93, 87, 64, 54, 106, 253, 252, 125,
	85, 94, 92, 92, 92, 92, 93, 93, 94, 95, 88, 68, 61, 100, 253, 253, 132, 82, 92, 90, 91, 107, 155, 233,
	255, 255, 161, 39, 49, 45, 42, 39, 37, 34, 31, 28, 26, 23, 21, 19, 16, 14, 12, 9, 8, 6, 5, 5,
	4, 3, 2, 2, 1, 1, 0, 0, 1, 1, 1, 2, 2, 2, 2, 3, 3, 4, 6, 7, 9, 10, 11, 14,
	15, 16, 18, 20, 22, 24, 27, 30, 33, 38, 32, 210, 255, 183, 39, 60, 61, 64, 69, 73, 78, 78, 98, 244,
	255, 221, 101, 108, 106, 135, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 250, 133, 134, 134, 132,
	123, 186, 248, 255, 255, 255, 243, 244, 255, 255, 255, 213, 130, 110, 118, 114, 114, 115, 106, 122, 207, 255, 255, 255,
	244, 236, 243, 255, 255, 255, 202, 108, 89, 95, 91, 93, 76, 159, 255, 211, 72, 80, 78, 71, 93, 251, 255, 169,
	55, 70, 69, 52, 133, 255, 222, 55, 59, 57, 54, 225, 255, 171, 41, 59, 56, 56, 57, 58, 60, 62, 64, 67,
	70, 73, 79, 68, 177, 255, 237, 97, 99, 106, 97, 195, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 250, 150,
	148, 180, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 242, 146, 144, 167, 255, 255, 255, 255, 255,
	255, 255, 255, 255, 255, 223, 141, 76, 83, 77, 71, 66, 61, 56, 50, 45, 40, 35, 30, 26, 23, 19, 16, 14,
	11, 10, 8, 6, 5, 4, 3, 2, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 2, 2, 3, 4,
	5, 6, 7, 8, 9, 10, 11, 12, 14, 15, 17, 18, 21, 23, 26, 22, 147, 186, 128, 26, 42, 41, 44, 47,
	50, 53, 58, 49, 120, 185, 188, 105, 67, 73, 92, 186, 187, 186, 186, 186, 186, 187, 187, 187, 188, 188, 188, 189,
	172, 88, 89, 88, 88, 88, 77, 103, 158, 207, 242, 255, 253, 229, 182, 123, 72, 72, 77, 74, 73, 73, 72, 74,
	68, 65, 113, 175, 222, 250, 255, 250, 222, 172, 107, 55, 58, 63, 59, 59, 59, 46, 110, 191, 149, 45, 51, 49,
	49, 39, 148, 187, 74, 37, 45, 45, 33, 91, 187, 154, 35, 39, 37, 35, 157, 186, 119, 27, 40, 38, 38, 39,
	40, 41, 42, 44, 46, 48, 50, 55, 46, 123, 186, 166, 66, 68, 73, 66, 136, 186, 185, 184, 184, 184, 184, 184,
	184, 184, 184, 168, 102, 99, 123, 186, 186, 185, 184, 184, 184, 184, 184, 184, 184, 184, 184, 184, 161, 94, 91, 109,
	186, 186, 185, 185, 185, 185, 184, 174, 147, 104, 58, 44, 52, 46, 42, 39, 36, 33, 29, 26, 23, 20, 17, 14,
	12, 10, 9, 7, 6, 5, 4, 3, 2, 2, 1, 1, 0, 0, 0, 0, 0, 0,
};

static int s_iRcLogoExtra;	// the rows added under the game's picture

BitmapTGA *RcMenuLogo( const char *pszFile )
{
	int len = 0;
	unsigned char *pFile = gEngfuncs.COM_LoadFile( (char *)pszFile, 5, &len );
	if ( !pFile )
		return NULL;

	BitmapTGA *pImage = NULL;
	if ( len > 18 )
	{
		int wide = pFile[12] | ( pFile[13] << 8 ), tall = pFile[14] | ( pFile[15] << 8 );
		int add = RC_RECOMP_TOP + RC_RECOMP_H + 1 - tall, from = 18 + pFile[0];
		// the game's picture: uncompressed, 32 bits, bottom row first; a mod's own in another form or size stays alone
		if ( pFile[2] == 2 && pFile[16] == 32 && !( pFile[17] & 0x30 ) && wide >= RC_RECOMP_W && wide <= 2048 && tall <= RC_RECOMP_TOP &&
			tall > 0 && len >= from + wide * tall * 4 )
		{
			int size = 18 + wide * ( tall + add ) * 4;
			unsigned char *buf = new unsigned char[size];
			memset( buf, 0, size );
			memcpy( buf, pFile, 18 );
			buf[0] = 0;
			buf[14] = ( tall + add ) & 255;
			buf[15] = ( tall + add ) >> 8;
			memcpy( buf + 18 + wide * add * 4, pFile + from, wide * tall * 4 );
			for ( int y = 0; y < RC_RECOMP_H; y++ )
			{
				unsigned char *px = buf + 18 + ( ( tall + add - 1 - RC_RECOMP_TOP - y ) * wide + ( wide - RC_RECOMP_W ) / 2 ) * 4;
				for ( int x = 0; x < RC_RECOMP_W; x++, px += 4 )
				{
					px[0] = px[1] = px[2] = 255;
					px[3] = s_ucRcRecompiled[y * RC_RECOMP_W + x];
				}
			}
			pImage = vgui_LoadTGAFromMemory( buf, size );
			delete [] buf;
			if ( pImage )
				s_iRcLogoExtra = add;
		}
	}
	gEngfuncs.COM_FreeFile( pFile );
	return pImage ? pImage : vgui_LoadTGA( pszFile );
}

// where the logo goes: its lower edge where the game's picture had it, clear of New Game (RcMenuScale's fit)
int RcMenuLogoTop( Image *pLogo )
{
	int wide, tall;
	pLogo->getSize( wide, tall );
	return ScreenHeight / 2 - RcMenuScaled( ( tall - s_iRcLogoExtra ) * 3 + s_iRcLogoExtra );
}

static CGameMenu *s_pRcMain;
static CRcUiWordmark *s_pRcWord;
static CRcUiButton *s_pRcItem[RC_MAIN_ITEMS];
static const RcMainItem_t *s_pRcPage = s_RcMainPage;
static int s_nRcPage = RC_MAIN_ITEMS;
static int s_iRcModern = -1;	// the look the menu shows now, -1 before the first
static bool s_bRcItems = true;	// the menu shows its entries (the custom campaign list hides them)
static float s_flRcScale;
static int s_iRcArmed = -1;

static void RcMainMenu_Item( int i );

class CRcMainHandler : public ActionSignal
{
public:
	CRcMainHandler( int i ) { m_i = i; }
	virtual void actionPerformed( Panel *panel ) { RcMainMenu_Item( m_i ); }
private:
	int m_i;
};

// the picture menu's rows, their buttons and its logo
static void RcMainMenu_Pictures( bool bShow )
{
	CGameMenu *m = s_pRcMain;
	Panel *pPanels[] =
	{
		// B497: not Join Server and Host Server, which stay hidden
		m->m_pLogo_guess, m->m_pNewGame_guess, m->m_pLoadGame_guess, m->m_pCustom_guess, m->m_pOptions_guess,
		m->m_pLanguage_guess, m->m_pUnlockables_guess, m->m_pExtras_guess, m->m_pQuit_guess, m->m_pNewGameButton_guess,
		m->m_pLoadGameButton_guess, m->m_pCustomButton_guess, m->m_pOptionsButton_guess, m->m_pLanguageButton_guess,
		m->m_pUnlockablesButton_guess, m->m_pExtrasButton_guess, m->m_pQuitButton_guess,
	};
	for ( int i = 0; i < (int)( sizeof( pPanels ) / sizeof( pPanels[0] ) ); i++ )
	{
		if ( pPanels[i] )
			pPanels[i]->setVisible( bShow );
	}
	RcCoopMenu_Show( bShow );
	RcAchMenu_Show( bShow );	// B564
}

// the wordmark and the page's entries as one block in the middle of the screen; the block's height is the main
// page's, so the wordmark stays put between pages
static void RcMainMenu_Layout( void )
{
	if ( !s_pRcMain )
		return;
	bool bShow = s_iRcModern == 1 && s_bRcItems;
	s_flRcScale = RcUiScale();
	int pitch = RcUiS( 40 ), itemTall = RcUiS( 36 ), itemWide = RcUiS( 460 );
	int wordTall = s_pRcWord->blockTall();
	int gap = RcUiS( 56 );
	int top = ( ScreenHeight - ( wordTall + gap + (int)RC_MAIN_ITEMS * pitch ) ) / 2;
	if ( top < RcUiS( 16 ) )
		top = RcUiS( 16 );
	s_pRcWord->setBounds( 0, top, ScreenWidth, wordTall + RcUiS( 8 ) );
	s_pRcWord->setVisible( bShow );
	for ( int i = 0; i < (int)RC_MAIN_ITEMS; i++ )
	{
		CRcUiButton *p = s_pRcItem[i];
		if ( i < s_nRcPage )
		{
			p->setRcText( s_pRcPage[i].text );
			p->setBounds( ( ScreenWidth - itemWide ) / 2, top + wordTall + gap + i * pitch, itemWide, itemTall );
			p->setVisible( bShow );
		}
		else
			p->setVisible( false );
	}
}

static void RcMainMenu_SetPage( const RcMainItem_t *pPage, int n )
{
	s_pRcPage = pPage;
	s_nRcPage = n;
	s_iRcArmed = -1;
	RcMainMenu_Layout();
}

static void RcMainMenu_Item( int i )
{
	if ( !s_pRcMain || i < 0 || i >= s_nRcPage )
		return;
	int cmd = s_pRcPage[i].cmd;
	switch ( cmd )
	{
	case RC_CMD_COOP:
		RcCoopMenu_Open();
		break;
	case RC_CMD_ACH:	// B564: the main page is there when the player comes back
		RcMainMenu_SetPage( s_RcMainPage, RC_MAIN_ITEMS );
		RcAchMenu_Open();
		break;
	case RC_CMD_EXTRAS:
		gEngfuncs.pfnPlaySoundByName( "ui/3d_click.wav", 0.5 );
		RcMainMenu_SetPage( s_RcExtrasPage, sizeof( s_RcExtrasPage ) / sizeof( s_RcExtrasPage[0] ) );
		break;
	case RC_CMD_BACK:
		gEngfuncs.pfnPlaySoundByName( "ui/3d_click.wav", 0.5 );
		RcMainMenu_SetPage( s_RcMainPage, RC_MAIN_ITEMS );
		break;
	default:
		// a screen of its own: the main page is there when the player comes back
		RcMainMenu_SetPage( s_RcMainPage, RC_MAIN_ITEMS );
		s_pRcMain->ActionSignal( cmd );
		break;
	}
}

// CGameMenu::CGameMenu, at its end
void RcMainMenu_Create( CGameMenu *pMenu )
{
	s_pRcMain = pMenu;
	s_pRcWord = new CRcUiWordmark( 0, 0, ScreenWidth, 10 );
	s_pRcWord->setParent( pMenu );
	s_pRcWord->setVisible( false );
	for ( int i = 0; i < (int)RC_MAIN_ITEMS; i++ )
	{
		s_pRcItem[i] = new CRcUiButton( "", 0, 0, 10, 10, CRcUiButton::STYLE_ITEM, RCF_ITEM );
		s_pRcItem[i]->setRcCentred( true );
		s_pRcItem[i]->setParent( pMenu );
		s_pRcItem[i]->addActionSignal( new CRcMainHandler( i ) );
		s_pRcItem[i]->setVisible( false );
	}
}

// the menu has just shown (bItems) or hidden (the custom campaign list) its entries: in the modern look the
// pictures stay hidden and the text list follows
void RcMainMenu_Apply( bool bItems )
{
	if ( !s_pRcMain )
		return;
	s_bRcItems = bItems;
	int iModern = RcUiModern() ? 1 : 0;
	if ( iModern )
		RcMainMenu_Pictures( false );
	else if ( s_iRcModern == 1 && bItems )
		RcMainMenu_Pictures( true );	// rc_menu_text was just cleared
	s_iRcModern = iModern;
	if ( bItems )
	{
		s_pRcPage = s_RcMainPage;
		s_nRcPage = RC_MAIN_ITEMS;
	}
	RcMainMenu_Layout();
}

// CGameMenu::solve, each frame: a changed look or scale, and the rollover sound
void RcMainMenu_Solve( void )
{
	if ( !s_pRcMain )
		return;
	int iModern = RcUiModern() ? 1 : 0;
	if ( iModern != s_iRcModern )
		RcMainMenu_Apply( s_bRcItems );
	else if ( RcUiScale() != s_flRcScale )
		RcMainMenu_Layout();
	if ( s_iRcModern != 1 )
		return;
	int iArmed = -1;
	for ( int i = 0; i < s_nRcPage; i++ )
	{
		if ( s_pRcItem[i]->isVisible() && s_pRcItem[i]->isArmed() )
			iArmed = i;
	}
	if ( iArmed >= 0 && iArmed != s_iRcArmed )
		gEngfuncs.pfnPlaySoundByName( "ui/3d_rollover.wav", 0.5 );
	s_iRcArmed = iArmed;
}

// the modern look hides the picture menu's Story Co-op entry too (rc_coopmenu.cpp)
bool RcMainMenu_Modern( void )
{
	return s_iRcModern == 1;
}

//-----------------------------------------------------------------------------
// B409: the New Game screen (CDifficulty, a 640 x 480 picture with four difficulty buttons, Back and a developer
// commentary check) in the same look: a panel with the four difficulties as rows (Nightmare greyed until it is
// unlocked), the commentary as a row that turns on and off (once unlocked), and Back. Each row runs what its picture
// button ran (CDifficulty::ActionSignal 1 to 5), so the custom campaigns and the c_difficulty_settings map work as
// before. Only with rc_menu_text 1 (B410); the picture is the default.
//-----------------------------------------------------------------------------
#include "Difficulty_guess.h"

static CDifficulty *s_pRcNew;
static CRcUiFrame *s_pRcNewFrame;
static CRcUiButton *s_pRcNewSkill[4], *s_pRcNewCommentary, *s_pRcNewBack;
static float s_flRcNewScale;

class CRcNewHandler : public ActionSignal
{
public:
	CRcNewHandler( int cmd ) { m_cmd = cmd; }
	virtual void actionPerformed( Panel *panel )
	{
		if ( !s_pRcNew )
			return;
		if ( m_cmd == 4 && !( gHUD.m_iUnlocks_guess & 32 ) )
			return;
		gEngfuncs.pfnPlaySoundByName( "ui/3d_click.wav", 0.5 );
		if ( m_cmd == 6 )
		{
			// the developer commentary
			bool bOn = gEngfuncs.pfnGetCvarFloat( "dev_commentary" ) == 0;
			gEngfuncs.pfnClientCmd( bOn ? "dev_commentary 1\n" : "dev_commentary 0\n" );
			gEngfuncs.Cvar_SetValue( "dev_commentary", bOn ? 1 : 0 );	// shown at once
			s_pRcNewCommentary->setRcSelected( bOn );
			s_pRcNewCommentary->setRcText( bOn ? "Developer commentary: on" : "Developer commentary: off" );
			return;
		}
		s_pRcNew->ActionSignal( m_cmd );
	}
private:
	int m_cmd;
};

static void RcNewGame_Layout( void )
{
	s_flRcNewScale = RcUiScale();
	int W = RcUiS( 440 ), pitch = RcUiS( 44 ), rowTall = RcUiS( 38 );
	int band = s_pRcNewFrame->bandTall(), pad = RcUiS( 24 );
	int comment = s_pRcNewCommentary->isVisible() ? RcUiS( 10 ) + pitch : 0;	// the commentary's row, once unlocked
	int H = band + RcUiS( 18 ) + 4 * pitch + comment + RcUiS( 18 ) + RcUiS( 34 ) + RcUiS( 20 );
	s_pRcNewFrame->setBounds( ( ScreenWidth - W ) / 2, ( ScreenHeight - H ) / 2, W, H );
	int y = band + RcUiS( 18 );
	for ( int i = 0; i < 4; i++ )
		s_pRcNewSkill[i]->setBounds( pad, y + i * pitch, W - 2 * pad, rowTall );
	y += 4 * pitch + RcUiS( 10 );
	s_pRcNewCommentary->setBounds( pad, y, W - 2 * pad, rowTall );
	s_pRcNewBack->setBounds( W - pad - RcUiS( 120 ), H - RcUiS( 20 ) - RcUiS( 34 ), RcUiS( 120 ), RcUiS( 34 ) );
}

// CDifficulty::CDifficulty, at its end
void RcNewGame_Create( CDifficulty *pPanel )
{
	static const char *s_pszSkill[4] = { "Easy", "Normal", "Hard", "Nightmare" };
	s_pRcNew = pPanel;
	s_pRcNewFrame = new CRcUiFrame( "New Game", 0, 0, 10, 10 );
	s_pRcNewFrame->setParent( pPanel );
	for ( int i = 0; i < 4; i++ )
	{
		s_pRcNewSkill[i] = new CRcUiButton( s_pszSkill[i], 0, 0, 10, 10, CRcUiButton::STYLE_ROW, RCF_BODY );
		s_pRcNewSkill[i]->setParent( s_pRcNewFrame );
		s_pRcNewSkill[i]->addActionSignal( new CRcNewHandler( i + 1 ) );
	}
	s_pRcNewCommentary = new CRcUiButton( "", 0, 0, 10, 10, CRcUiButton::STYLE_ROW, RCF_BODY );
	s_pRcNewCommentary->setParent( s_pRcNewFrame );
	s_pRcNewCommentary->addActionSignal( new CRcNewHandler( 6 ) );
	s_pRcNewBack = new CRcUiButton( "Back", 0, 0, 10, 10, CRcUiButton::STYLE_BOX, RCF_BUTTON );
	s_pRcNewBack->setParent( s_pRcNewFrame );
	s_pRcNewBack->addActionSignal( new CRcNewHandler( 5 ) );
	s_pRcNewFrame->setVisible( false );
}

// CDifficulty::setVisible( true ), after it chose its picture: the panel in the modern look, or the picture
void RcNewGame_Show( void )
{
	if ( !s_pRcNew )
		return;
	bool bModern = RcUiModern();
	s_pRcNew->m_pImagePanel_guess->setVisible( !bModern );
	if ( bModern )
		s_pRcNew->m_CommentaryButton_guess.setVisible( false );
	s_pRcNewFrame->setVisible( bModern );
	if ( !bModern )
		return;
	bool bCampaign = gViewPort && gViewPort->m_pGameMenu_guess && gViewPort->m_pGameMenu_guess->m_pszCampaign_guess;
	s_pRcNewFrame->setRcTitle( bCampaign ? "Custom Campaign" : "New Game" );
	s_pRcNewSkill[3]->setRcDisabled( !( gHUD.m_iUnlocks_guess & 32 ) );
	s_pRcNewSkill[3]->setRcText( ( gHUD.m_iUnlocks_guess & 32 ) ? "Nightmare" : "Nightmare (locked)" );
	bool bOn = gEngfuncs.pfnGetCvarFloat( "dev_commentary" ) != 0;
	s_pRcNewCommentary->setRcSelected( bOn );
	s_pRcNewCommentary->setRcText( bOn ? "Developer commentary: on" : "Developer commentary: off" );
	s_pRcNewCommentary->setVisible( ( gHUD.m_iUnlocks_guess & 0x400000 ) != 0 );
	RcNewGame_Layout();
}
