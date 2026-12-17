// expect: thing info_target at 10 20 30
// expect: after it null
// expect: made mine 5 6 7 msg
// expect: gone false info_target mine
// expect: does nothing
// expect: [sound] doors/test.wav
// expect: in range 2
// never: FAIL
void Lever()
{
    if (Store::GetBool("done"))
        return;
    Store::SetBool("done", true);
    Entity@ t = FindByName("thing");
    Print(t.name + " " + t.classname + " at " + t.origin.ToString());
    Print("after it " + (FindByName("thing", t) is null ? "null" : "FAIL"));
    if (FindByName("thing") !is t || FindByName("nobody") !is null)
        Print("FAIL the same entity twice");
    Entity@ m = CreateEntity("info_target", Vector(5, 6, 7));
    m.SetKey("targetname", "mine").SetKey("message", "msg").Spawn();
    m.SetModel("models/test.mdl");
    Print("made " + m.name + " " + m.origin.ToString() + " " + m.GetKey("message"));
    int n = 0;
    for (Entity@ e = FindInSphere(Vector(0, 0, 0), 100); e !is null; @e = FindInSphere(Vector(0, 0, 0), 100, e))
        if (e.classname == "info_target")
            n++;
    Print("in range " + n);
    m.PlaySound("doors/test.wav");
    m.origin = m.origin + Vector(1, 0, 0);
    if ((m.origin - Vector(6, 6, 7)).Length() > 0.01)
        Print("FAIL moved");
    m.Remove();
    Print("gone " + m.valid + " " + m.classname + " " + m.name);
    m.health = 50;
    m.Damage(10);
    m.Use();
    m.SetKey("message", "x").Spawn();
    Print("does nothing");
}
