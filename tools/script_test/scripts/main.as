// The campaign's script: runs on every map of it.
#recof_api 1
#include "lib/shared.as"

void OnPrecache()
{
    PrecacheSound("doors/test.wav");
    PrecacheModel("models/test.mdl");
    PrecacheEntity("info_target");
}

void OnMapStart()
{
    Print("main starts on " + Game::MapName() + ", " + Shared());
}
