// expect: killed monster_generic beast by Simon
// never: FAIL
void OnMonsterKilled(Entity@ monster, Entity@ killer)
{
    Print("killed " + monster.classname + " " + monster.name + " by " + killer.name);
}
void Lever(Player@ who)
{
    Entity@ m = FindByName("beast");
    if (m !is null && m.alive)
        m.Damage(50, who);
}
