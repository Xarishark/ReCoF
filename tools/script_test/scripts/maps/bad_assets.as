// expect: PrecacheSound works only in OnPrecache
// expect: there is no entity not_an_entity
void OnPrecache() { PrecacheEntity("not_an_entity"); }
void Lever() { PrecacheSound("doors/test.wav"); PrecacheSound("doors/other.wav"); }
