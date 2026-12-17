// expect: seen 0 text none
void OnMapStart()
{
    Print("seen " + Store::GetInt("seen") + " text " + Store::GetText("t", "none"));
    Store::SetInt("seen", Store::GetInt("seen") + 1);
    Store::SetText("t", "kept");
    Store::SetFloat("f", 1.25);
    if (Store::GetFloat("f") != 1.25 || !Store::Has("f"))
        Print("FAIL");
    Store::Remove("f");
    if (Store::Has("f"))
        Print("FAIL");
}
