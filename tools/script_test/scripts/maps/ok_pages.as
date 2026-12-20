// B606: pages. The script opens a page for the player, changes its elements, and hears what it sends.
// expect: [sent] shop.rml
// expect: [sent] money
// expect: [sent] 50 coins
// expect: [sent] hidden
// expect: [sent] value
// expect: [sent] 0123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789
// expect: page buy glock from Simon
// expect: page closed shop.rml from Simon
// expect: is not a page name
// expect: is not an id
// never: page bad
// never: FAIL
// client: rc_page buy glock
// client: rc_page closed shop.rml
// client: rc_page bad;name x
#recof_api 2

void OnPlayerSpawn(Player@ player)
{
    player.OpenPage("shop.rml");
    player.SetPageText("money", "50 coins");
    player.SetPageClass("buy", "hidden", false);
    player.SetPageAttribute("amount", "value", "3");
    string list = "";
    for (int i = 0; i < 20; i++)
        list += "0123456789";
    player.SetPageRml("list", list);
}

void OnPage(Player@ player, const string &in name, const string &in value)
{
    Print("page " + name + " " + value + " from " + player.name);
}

int g_Pulls;
void Lever(Player@ who)
{
    g_Pulls++;
    if (g_Pulls == 1)
        who.OpenPage("../secret.rml");
    if (g_Pulls == 2)
        who.SetPageText("bad id", "x");
    if (g_Pulls == 3)
        who.ClosePage("shop.rml");
}
