// The script of the test campaign to play (tools/script_test/make_campaign.py), as its scripts/main.as.
// expect: demo: start on ok_demo
// expect: demo: player in, visit 1
// expect: demo: button 3
// expect: demo: monster made
// expect: demo: monster killed
// never: FAIL
int g_Seconds;

void OnPrecache()
{
    PrecacheEntity("monster_generic");
    if (FindByClass("func_button") !is null)    // the real map: something worth fighting
        PrecacheEntity("monster_slower");
}

void OnMapStart()
{
    Print("demo: start on " + Game::MapName());
    Timer::Every(1, @Clock);
}

void OnMapRestore()
{
    Print("demo: " + Game::MapName() + " restored, button pressed " + Store::GetInt("button") + " times");
    Timer::Every(1, @Clock);
}

void Clock()
{
    g_Seconds++;
    if (g_Seconds % 30 == 0)
        Print("demo: " + g_Seconds + " s here, " + FindPlayerPlace());
}

string FindPlayerPlace()
{
    Player@ player = GetPlayer();
    return player is null ? "nobody" : player.name + " at " + player.origin.ToString();
}

void OnPlayerSpawn(Player@ player)
{
    int visits = Store::GetInt("visits") + 1;
    Store::SetInt("visits", visits);
    Print("demo: player in, visit " + visits);
    player.ShowText("Scripts work, " + player.name + "\nvisit " + visits + ", button pressed " + Store::GetInt("button") + " times", 6, 0.3);
}

void OnUse(Player@ player, Entity@ used)
{
    Print("demo: used " + used.classname + " " + used.name);
}

// the trigger_script the test map's button fires
void Lever(Player@ who)
{
    int n = Store::GetInt("button") + 1;
    Store::SetInt("button", n);
    Print("demo: button " + n);
    ShowTextAll("Button pressed " + n + " times", 3, 0.6, Vector(255, 80, 60));
    if (n % 3 != 0)
        return;
    ShakeScreen(GetPlayer().origin, 8, 60, 1.5, 1000);
    Entity@ start = FindByClass("info_player_start");
    string kind = start is null ? "monster_generic" : "monster_slower";
    Vector place = start is null ? Vector(0, 0, 0) : start.origin;
    Entity@ m = CreateEntity(kind, place);
    m.SetKey("targetname", "demo_monster");
    if (start !is null)
        m.Spawn();
    Print("demo: monster made");
    if (start is null)
        FindByName("beast").Damage(100, who);
}

void OnMonsterKilled(Entity@ monster, Entity@ killer)
{
    Print("demo: monster killed");
    ShowMessageAll("A script saw that monster die");
}

void OnPlayerDeath(Player@ player)
{
    Print("demo: player died");
}

void OnLevelChange(const string &in map)
{
    Print("demo: leaving for " + map);
}
