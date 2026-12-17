// expect: stopped, it took too long
// expect: the map script is switched off
// never: FAIL
void Lever() { while (true) {} }
void OnLevelChange(const string &in map) { Print("FAIL still on"); }
