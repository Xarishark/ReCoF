// expect: too much memory
// never: FAIL
array<string> g;
void Lever()
{
    string s = "0123456789";
    while (s.length() < 8000) s += s;
    while (true) g.insertLast(s);
}
