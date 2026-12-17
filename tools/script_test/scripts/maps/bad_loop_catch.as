// expect: stopped, it took too long
// never: FAIL
void Lever()
{
    while (true) { try { while (true) {} } catch { Print("FAIL caught"); } }
}
