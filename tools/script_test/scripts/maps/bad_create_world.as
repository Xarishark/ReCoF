// expect: a script cannot create worldspawn
void Lever() { CreateEntity("worldspawn", Vector(0, 0, 0)).Spawn(); }
