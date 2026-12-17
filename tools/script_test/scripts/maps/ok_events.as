// expect: main starts on ok_events, shared 7
// expect: start, players 0
// expect: player Simon came in, number 1
// expect: [sent] Welcome Simon
// expect: lever 1 by Simon
// expect: lever 2 by Simon
// expect: lever 3 by Simon
// expect: [sent] Three levers
// expect: every 3
// expect: after
// expect: used ok
// never: every 4
// never: FAIL
int g_Every, g_Timer;

void OnMapStart()
{
    Print("start, players " + GetPlayers().length());
    Timer::After(0.3, @Later);
    g_Timer = Timer::Every(0.2, @Again);
}
void OnMapRestore() { Print("FAIL restore"); }
void Later() { Print("after"); }
void Again()
{
    g_Every++;
    Print("every " + g_Every);
    if (g_Every == 3)
        Timer::Stop(g_Timer);
}
void OnPlayerSpawn(Player@ player)
{
    Print("player " + player.name + " came in, number " + player.number);
    player.ShowText("Welcome " + player.name);
    Entity@ e = player;
    Player@ back = cast<Player>(e);
    if (back !is player || !e.isPlayer || GetPlayers().length() != 1 || GetPlayers()[0] !is player || GetPlayer() !is player)
        Print("FAIL casts");
    Entity@ thing = FindByName("thing");
    if (thing is null || cast<Player>(thing) !is null)
        Print("FAIL thing is a player");
    thing.Use(player);
    Print("used ok");
}
void Lever(Player@ who)
{
    int n = Store::GetInt("levers") + 1;
    Store::SetInt("levers", n);
    Print("lever " + n + " by " + who.name);
    if (n == 3)
        ShowTextAll("Three levers");
}
