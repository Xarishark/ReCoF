// expect: a position outside the world
// never: FAIL
void Lever()
{
    Player@ p = GetPlayer();
    p.health = sqrt(-1.0f);
    if (p.health != 100)
        Print("FAIL health");
    p.origin = Vector(1e30f, 0, 0);
    Print("FAIL");
}
