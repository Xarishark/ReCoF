// expect: leaving for c_next
// expect: [changelevel] c_next mark
// expect: there is no map nowhere
void OnLevelChange(const string &in map) { Print("leaving for " + map); }
void Lever()
{
    Game::ChangeLevel("c_next", "mark");
    Game::ChangeLevel("nowhere");
}
