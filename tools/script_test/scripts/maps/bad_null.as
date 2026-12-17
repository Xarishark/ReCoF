// expect: Null pointer access, in void Lever()
// expect: still here
void Lever() { Entity@ e = FindByName("nobody"); e.Use(); }
void OnPlayerSpawn(Player@ player) { Timer::After(2, @Still); }
void Still() { Print("still here"); }
