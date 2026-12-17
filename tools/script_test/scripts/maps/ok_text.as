// expect: a=1 b=2.5 c=true
// expect: 3 parts a|b|c
// expect: 1.50 HELLO hello -1 2
// expect: xbxb 12 3.25
// never: FAIL
void OnMapStart()
{
    Print("a=" + 1 + " b=" + 2.5 + " c=" + true);
    array<string>@ p = "a,b,c".split(",");
    Print(p.length() + " parts " + join(p, "|"));
    Print(formatFloat(1.5) + " " + "Hello".toUpper() + " " + "Hello".toLower() + " " + "abc".findFirst("x") + " " + "abcb".substr(0, 3).findLast("c"));
    Print("abab".replace("a", "x") + " " + parseInt("12 eggs") + " " + parseFloat("3.25"));
    string s = "x";
    s += 5;
    if (s != "x5" || s < "a" || s[0] != 120 || "".isEmpty() == false)
        Print("FAIL strings");
}
