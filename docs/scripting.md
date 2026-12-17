# Campaign scripts

A custom campaign can have scripts: small text files that make things happen on its maps. Count levers, change a puzzle each game, send monsters when a timer runs out, remember on map five what the player did on map one.

Scripts are written in [AngelScript](https://www.angelcode.com/angelscript/), a language that looks like simple C++. Sven Co-op uses it on the same engine. Players install nothing extra: the scripts are in the campaign's folder.

Every function a script can call is in the [script API](script-api.md).

## Where the files go

```text
cryoffear/custom/mycampaign/
    maps/            the maps and the .custom file
    scripts/
        main.as          runs on every map of the campaign
        maps/
            c_mymap.as   runs on c_mymap only
        lib/             anything you include from the others
```

Both files are optional. A map has to be in the campaign's own `maps` folder for its scripts to run, so scripts never touch Cry of Fear's story.

## Your first script

Save this as `scripts/maps/c_mymap.as`:

```cpp
void OnPlayerSpawn(Player@ player)
{
    player.ShowText("Hello, " + player.name);
}
```

Start the map from the game's Custom Campaign list, or in the console with `rc_campaign mycampaign` and then `map c_mymap`. The text shows when you come in.

`OnPlayerSpawn` is an event: you write the function and the game calls it. There are events for the map's start, a player coming in or dying, a monster killed, something used and a level change. The API page lists them all.

## Calling a script from Hammer

Put a `trigger_script` in the map and give it:

| Key | Value |
|---|---|
| `targetname` | its name, for example `lever_script` |
| `function` | the function to call, for example `LeverPulled` |
| `spawnflags` | `1` to work only once |

Anything that can trigger an entity can now call your function: a button, a `trigger_once`, a `multi_manager`. The function takes nothing, the player who set it off, or the activator and the caller:

```cpp
void LeverPulled(Player@ who)
{
    if (who !is null)
        who.ShowText("You pulled the lever");
}

void SomethingElse(Entity@ activator, Entity@ caller)
{
    Print("called by " + caller.name);
}
```

`who` is `null` when it was not a player, so check it first.

## A puzzle that remembers

Three levers open a door, also when the player saves in between or comes back later:

```cpp
void PullLever(Player@ who)
{
    int pulled = Store::GetInt("levers") + 1;
    Store::SetInt("levers", pulled);

    if (pulled < 3)
        ShowTextAll("Something clicked. " + (3 - pulled) + " to go.");
    else if (pulled == 3)
    {
        FireTargets("secret_door");
        ShowTextAll("Something opened upstairs...");
    }
}
```

**Your own variables start again on every map and after every load.** What has to last goes into the Store, which is kept through level changes and saves, and emptied by a new game.

## Timers

```cpp
int g_Seconds;
int g_Clock;

void StartCountdown()
{
    g_Seconds = 10;
    g_Clock = Timer::Every(1, @Tick);
}

void Tick()
{
    g_Seconds--;
    ShowTextAll("" + g_Seconds, 1);
    if (g_Seconds <= 0)
    {
        Timer::Stop(g_Clock);
        FireTargets("the_end");
    }
}
```

Timers are not in saves. If one has to go on after a load, start it again in `OnMapRestore`.

## Making entities

Sounds, models and entities that are not in the map have to be asked for while it loads, in `OnPrecache`:

```cpp
void OnPrecache()
{
    PrecacheEntity("monster_slower");
    PrecacheSound("doors/doorstop1.wav");
}

void Ambush(Player@ who)
{
    for (Entity@ spot = FindByName("ambush_spot"); spot !is null; @spot = FindByName("ambush_spot", spot))
    {
        Entity@ monster = CreateEntity("monster_slower", spot.origin, spot.angles);
        monster.SetKey("targetname", "ambush_monster").Spawn();
    }
    if (who !is null)
        who.PlaySound("doors/doorstop1.wav");
}

void OnMonsterKilled(Entity@ monster, Entity@ killer)
{
    if (monster.name == "ambush_monster" && FindByName("ambush_monster") is null)
        FireTargets("ambush_over");
}
```

Here `ambush_spot` is the name of a few `info_target` in the map. Notice the `@`: `@spot = ...` points the variable at another entity.

An entity can disappear while you still hold it. That is safe: `entity.valid` becomes false, and everything else does nothing.

## Sharing code

```text
#include "lib/puzzles.as"
```

The path starts at the `scripts` folder. A map's script also runs beside `main.as`, and a `trigger_script` finds functions in both, the map's first.

`#recof_api 1` at the top of a file says which script API it was written for. A player with an older ReCoF then gets a clear message instead of strange errors.

## Co-op

Scripts run in the host's game, once for everyone. Use `GetPlayers()` to reach all players and the player you are given to reach one. `Game::IsCoop()` tells the two apart when you need it.

## Finding mistakes

- The console says what is wrong, with the file and the line: `maps/c_mymap.as (12): Null pointer access, in void LeverPulled(Player@)`.
- `rc_script_check mycampaign` in the console checks all scripts of a campaign without playing it.
- `Print("...")` writes to the console.
- `rc_script_api` writes `cryoffear/as.predefined`. Copy it next to your scripts and the AngelScript extension of VS Code completes ReCoF's functions and marks mistakes as you type.

## What scripts cannot do

Scripts come from people you do not know, so they get only what is in the API: no files, no internet, no console, no programs. They also have limits that a normal script never meets:

| Limit | What happens |
|---|---|
| half a second for each call (3 seconds while the map loads) | the script is switched off until the next map |
| 32 MB of memory, 10000 objects | the script is switched off until the next map |
| 25 errors on one map | the script is switched off until the next map |
| 16384 characters in a text, 256 timers, 128 names in the Store | an error in the console, and that call ends |
| 64 texts, sounds and screen effects in one frame | the rest of that frame's are left out |

An error ends only the call it is in. The game goes on.
