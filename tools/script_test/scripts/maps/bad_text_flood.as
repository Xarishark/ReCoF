// expect: too much text given to entities
void Lever()
{
    Entity@ e = FindByName("thing");
    for (int i = 0; true; i++) e.SetKey("message", "a long text that is different every time it is set, number " + i);
}
