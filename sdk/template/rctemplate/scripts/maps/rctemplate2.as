// The template's scripted keypad (ReCoF script API 2: pages). The button of the last room calls OpenKeypad through
// its trigger_script; the page resource/rml/keypad.rml sends "digit", "clear" and "enter"; the right code fires
// tpl_end, the ending. A second page, hint.rml, only shows over the game (no cursor) until the keypad is solved.
#recof_api 2

const string CODE = "1987";	// written in the first room's note (notes/tplnote1.txt)
string g_Typed;

void OnPlayerSpawn(Player@ player)
{
    if (!Store::GetBool("tpl_solved"))
        player.OpenPage("hint.rml", false);
}

void OpenKeypad(Player@ who)
{
    if (who is null || Store::GetBool("tpl_solved"))
        return;
    g_Typed = "";
    who.OpenPage("keypad.rml");
    ShowCode(who);
}

void ShowCode(Player@ player)
{
    player.SetPageText("display", g_Typed + "----".substr(g_Typed.length()));
}

void OnPage(Player@ player, const string &in name, const string &in value)
{
    if (name == "digit" && value.length() == 1 && g_Typed.length() < 4)
    {
        g_Typed += value;
        player.SetPageClass("display", "wrong", false);
    }
    else if (name == "clear")
        g_Typed = "";
    else if (name == "enter")
    {
        if (g_Typed == CODE)
        {
            Store::SetBool("tpl_solved", true);
            player.ClosePage("keypad.rml");
            player.ClosePage("hint.rml");
            FireTargets("tpl_end", player);
            return;
        }
        g_Typed = "";
        player.SetPageClass("display", "wrong", true);
    }
    ShowCode(player);
}
