#include "lib/shared.as"
string Shared() { return "shared " + g_Shared; }
int g_Shared = 7;
