// ReCoF: the setup step of RecompLauncher (rc_prepare.cpp)

#ifndef RC_PREPARE_H
#define RC_PREPARE_H

// true when --prepare is the first argument
bool RcPrepare_Wanted( const char *lpCmdLine );

// Runs the step without a window; the exit code of the program, 0 when the game is ready
int RcPrepare_Run( void );

#endif // RC_PREPARE_H
