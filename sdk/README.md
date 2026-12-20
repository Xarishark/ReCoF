# ReCoF mapper kit

Tools for making Cry of Fear campaigns with ReCoF. The guide is [docs/campaigns.md](../docs/campaigns.md); scripts are in [docs/scripting.md](../docs/scripting.md).

| File | What it is |
|---|---|
| `cryoffear.fgd` | The entity definitions for Hammer, J.A.C.K. and TrenchBroom: every entity the game has (470), the keys its code reads, its spawnflags, brush or point, and a model preview where the code names one. Made from the game's source by `tools/make_fgd.py`, so it lists what the game really reads. |
| `template/` | A campaign of two small rooms that shows the usual pieces: a save point, a note, a key and the door it opens, a monster, a level change, a chapter title and an ending with credits. `template/rctemplate` goes into `cryoffear/custom/` as it is; `template/mapsrc` holds its maps as .map files for J.A.C.K. or Hammer. See [template/README.md](template/README.md). Made by `tools/make_template.py`, which also compiles the maps with SDHLT. |

## Using the FGD

- J.A.C.K. and Hammer 3.5: Tools, Options, Game Configurations, Game Data files, Add, `cryoffear.fgd`. Remove other Cry of Fear or Half-Life FGDs from that configuration, or entities show twice.
- TrenchBroom: Preferences, Cry of Fear (or Half-Life) game, Entity Definitions, choose `cryoffear.fgd`.

Every key is plain text in the editor. Its description says how the game reads it ("as a whole number", "as a number with decimals", "as text") and in which C++ class, so `CBaseDoor::KeyValue` in `src/dlls/doors.cpp` is the place to look for what it does. An entity variable, such as `health`, `speed` or `message`, is listed where the entity's own code uses it. Spawnflags carry the names the code gives them (`Start open` is `SF_DOOR_START_OPEN`); a flag the code tests only by its number shows as `Flag <n>`. `[ReCoF]` marks what only ReCoF has.

## Regenerating

```
python tools/make_fgd.py           # writes sdk/cryoffear.fgd
python tools/make_fgd.py --check   # exit code 1 when the file is not what the source gives
```

Run it after changing an entity's `KeyValue`, `Spawn` or spawnflags in `src/dlls`.
