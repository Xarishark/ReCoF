# Script API

Everything a campaign's scripts can call, script API 2. The game writes this page itself (`rc_script_api` in the console), so it always matches what is there. How scripts work, with examples, is in [scripting.md](scripting.md).

## Events

Functions you write; the game calls them when it is time.

| Event | When |
|---|---|
| `void OnPrecache()` | The map is loading, every time: the only place for `PrecacheSound`, `PrecacheModel` and `PrecacheEntity`. |
| `void OnMapStart()` | The map starts for the first time. No player is in yet. |
| `void OnMapRestore()` | The map comes from a save, or the player came back to it: its entities are as they were left. Start your timers again here. |
| `void OnPlayerSpawn(Player@ player)` | A player comes in, or comes back after dying. |
| `void OnPlayerDeath(Player@ player)` | A player died. |
| `void OnMonsterKilled(Entity@ monster, Entity@ killer)` | A monster was killed. Its body may be gone already (`monster.valid`); its name and class can still be read. `killer` is null when nobody did it. |
| `void OnUse(Player@ player, Entity@ used)` | A player pressed the use key on something: a button, a door, an item. |
| `void OnLevelChange(const string &in map)` | The game leaves for another map. The last chance to write to the Store. |
| `void OnPage(Player@ player, const string &in name, const string &in value)` | A player's page (`OpenPage`) sent something: a button's `send name value`, or `closed` with the page's name when the player closed it with Escape. Check what it says: a page is the player's own game. |

## Text

| Call | What it does |
|---|---|
| **string** `uint length() const` | How many characters it has. |
| **string** `bool isEmpty() const` | True for "". |
| **string** `string substr(uint start, int count = -1) const` | A part of it; count -1 is up to the end. |
| **string** `int findFirst(const string &in what, uint start = 0) const` | Where what begins, or -1. |
| **string** `int findLast(const string &in what) const` | Where the last what begins, or -1. |
| **string** `string replace(const string &in from, const string &in to) const` | A copy with every from changed to to. |
| **string** `string toLower() const` | A copy in small letters. |
| **string** `string toUpper() const` | A copy in capitals. |
| **string** `array<string>@ split(const string &in by) const` | The parts between each by: "a,b".split(",") has "a" and "b". |
| `string join(const array<string> &in parts, const string &in by)` | The parts in one string, with by between them. |
| `int parseInt(const string &in text)` | The whole number a text starts with, or 0. |
| `float parseFloat(const string &in text)` | The number a text starts with, or 0. |
| `string formatFloat(double value, int decimals = 2)` | A number as text, with that many decimals. |

## Finding entities

| Call | What it does |
|---|---|
| `Entity@ FindByName(const string &in name, Entity@ after = null)` | The first entity with that name in Hammer (its targetname), or null. Give the last one found as after to get the next. |
| `Entity@ FindByClass(const string &in classname, Entity@ after = null)` | The same by class, for example `monster_slower`. |
| `Entity@ FindInSphere(const Vector &in center, float radius, Entity@ after = null)` | The same for what is within radius units of a point. |
| `array<Player@>@ GetPlayers()` | Every player in the game, dead ones too. In single player there is one. |
| `Player@ GetPlayer()` | The player in single player, the first living one in co-op, or null. |
| `Player@ GetNearestPlayer(const Vector &in point)` | The living player nearest to a point, or null. |

## Making things happen

| Call | What it does |
|---|---|
| `void FireTargets(const string &in name, Entity@ activator = null)` | Triggers everything with that name, as a button's target does. |
| `Entity@ CreateEntity(const string &in classname, const Vector &in origin, const Vector &in angles = Vector(0, 0, 0))` | A new entity. Set its keys with `SetKey`, then call `Spawn`. Its class has to be in the map or asked for with `PrecacheEntity`. |
| `void ShakeScreen(const Vector &in center, float amplitude, float frequency, float seconds, float radius)` | Shakes the view of the players within radius units. Amplitude is 0 to 16. |
| `void ShowTextAll(const string &in text, float seconds = 4, float y = 0.7, const Vector &in color = Vector(220, 220, 220), float x = -1)` | Text on every player's screen. x and y go from 0 to 1, -1 is the middle; color is red, green and blue from 0 to 255. |
| `void ShowMessageAll(const string &in text)` | A line in the game's own message style for every player. |

## Entity

| Call | What it does |
|---|---|
| **Entity** `bool valid (read only)` | False once it is gone. Everything else then does nothing and reads the last known name, class and place. |
| **Entity** `bool alive (read only)` | It has life left. |
| **Entity** `bool isPlayer (read only)` | It is a player; `cast<Player>(entity)` gives it as one, or null. |
| **Entity** `bool isMonster (read only)` | It is a monster. |
| **Entity** `string classname (read only)` | Its class, for example `func_door`. |
| **Entity** `string name` | Its name in Hammer (targetname); for a player the player's name, which a script cannot change. |
| **Entity** `Vector origin` | Where it is. Setting it moves it there at once; for a player it is a teleport. A brush entity's is where it moved from its place in Hammer. |
| **Entity** `Vector center (read only)` | The middle of its box: the right one for doors and other brush entities. |
| **Entity** `Vector angles` | Where it faces: pitch, yaw, roll. For a player, the view. |
| **Entity** `Vector velocity` | Its speed in units a second. |
| **Entity** `float health` | Its health, at least 1: use `Damage` to kill. |
| **Entity** `float maxHealth (read only)` | The most health it can have. |
| **Entity** `bool visible` | Drawn or not. A hidden one still blocks the way. |
| **Entity** `void Use(Entity@ activator = null)` | Triggers it, as something that targets it does. |
| **Entity** `void Damage(float amount, Entity@ attacker = null)` | Hurts it, and kills it when nothing is left. |
| **Entity** `void Remove()` | Takes it out of the map. Not for players. |
| **Entity** `float Distance(Entity@ other) const` | How far the other one is, in units. |
| **Entity** `bool CanSee(Entity@ other) const` | No wall is between the two. |
| **Entity** `void PlaySound(const string &in file, float volume = 1, float attenuation = 0.8, int pitch = 100)` | Plays a .wav of the sound folder from it. Attenuation 0 is heard everywhere. The sound has to be asked for with `PrecacheSound`. |
| **Entity** `void SetModel(const string &in file)` | Another model, asked for with `PrecacheModel`. |
| **Entity** `string GetKey(const string &in key) const` | A common key as text: target, message, spawnflags, speed, skin, body, renderamt... Empty for one that is not kept. |
| **Entity** `Entity@ SetKey(const string &in key, const string &in value)` | Sets a key as Hammer would. Most keys only count before `Spawn`. |
| **Entity** `Entity@ Spawn()` | Puts an entity made with `CreateEntity` into the map. |

## Player

| Call | What it does |
|---|---|
| **Player** `everything of Entity` | A player can be used wherever an Entity is asked for. |
| **Player** `int get_number() const property` | `player.number`: 1 to 32, the same all the time a player stays. |
| **Player** `bool Give(const string &in item)` | A weapon (`weapon_glock`), ammo (`ammo_glock`) or a thing for the inventory (`inventoryitems/apartmentkey.txt`). False when the inventory is full. |
| **Player** `bool Has(const string &in item) const` | Carries that weapon or inventory thing. |
| **Player** `bool Take(const string &in item)` | Takes an inventory thing away; false when the player has none. |
| **Player** `void ShowText(const string &in text, float seconds = 4, float y = 0.7, const Vector &in color = Vector(220, 220, 220), float x = -1)` | Text on this player's screen; see `ShowTextAll`. |
| **Player** `void ShowMessage(const string &in text)` | A line in the game's own message style. |
| **Player** `void ShowHint(const string &in key)` | A hint of `txtfiles/hints.txt`, once for each player. A campaign can have that file in its folder. |
| **Player** `void SetObjective(const string &in key)` | The current objective, by its name in `txtfiles/hints.txt`. |
| **Player** `void FadeOut(float seconds, const Vector &in color = Vector(0, 0, 0))` | The screen goes to a color and stays there until `FadeIn`. |
| **Player** `void FadeIn(float seconds, const Vector &in color = Vector(0, 0, 0))` | The screen comes back from a color. |
| **Player** `void PlayMusic(const string &in file, bool loop = false, float fade = 1)` | Plays an .mp3 of the mp3 folder (`aphall1.mp3`); a campaign can have its own mp3 folder. |
| **Player** `void StopMusic(float fade = 1)` | Stops the music. |
| **Player** `void SetControl(bool on)` | False holds the player in place, true lets go. Always give it back. |

## Pages

| Call | What it does |
|---|---|
| **Player** `void OpenPage(const string &in page, bool cursor = true)` | Shows a page of the campaign's `resource/rml` folder (`shop.rml`) to this player. With the cursor the player uses it with the mouse and the game waits (a shop, a keypad); without, it only shows over the game (a boss bar, a counter). Script API 2. |
| **Player** `void ClosePage(const string &in page = "")` | Closes that page, or every page of the scripts without a name. Pages close by themselves when a map starts: open them again in `OnMapStart` and `OnMapRestore`. |
| **Player** `void SetPageText(const string &in id, const string &in text)` | The text of the element with that id (`<span id="money"/>`), shown as it is. Up to 4000 characters. |
| **Player** `void SetPageRml(const string &in id, const string &in rml)` | The content of that element as RML: elements, classes, buttons with `onclick="send ..."`. Up to 4000 characters. |
| **Player** `void SetPageClass(const string &in id, const string &in name, bool on = true)` | Puts a class on that element or takes it off, for the page's style sheet to show it differently (`hidden`, `selected`). |
| **Player** `void SetPageAttribute(const string &in id, const string &in name, const string &in value)` | Sets an attribute of that element: `value` of an input, `src` of a picture, `style`. |

## Timers

| Call | What it does |
|---|---|
| `int Timer::After(float seconds, TimerFunc@ func)` | Calls a function of yours (`void Name()`) once, later: `Timer::After(3, @Name)`. Gives a number for `Stop`. Timers end with the map and are not in saves. |
| `int Timer::Every(float seconds, TimerFunc@ func)` | The same again and again. |
| `void Timer::Stop(int timer)` | Ends a timer. |

## The Store

| Call | What it does |
|---|---|
| `void Store::SetInt(const string &in name, int value)` | Keeps a whole number under a name of up to 31 characters. The Store goes through level changes and into saves; a new game empties it. It holds 128 names. |
| `int Store::GetInt(const string &in name, int missing = 0)` | Reads it, or gives missing when there is none. |
| `void Store::SetFloat(const string &in name, float value)` | The same for a number with decimals. |
| `float Store::GetFloat(const string &in name, float missing = 0)` | Reads it. |
| `void Store::SetBool(const string &in name, bool value)` | The same for true and false. |
| `bool Store::GetBool(const string &in name, bool missing = false)` | Reads it. |
| `void Store::SetText(const string &in name, const string &in value)` | The same for a text of up to 127 characters. |
| `string Store::GetText(const string &in name, const string &in missing = "")` | Reads it. |
| `bool Store::Has(const string &in name)` | Something is kept under that name. |
| `void Store::Remove(const string &in name)` | Forgets it. |

## Loading assets

| Call | What it does |
|---|---|
| `void PrecacheSound(const string &in file)` | Loads a .wav of the sound folder (`doors/open.wav`) with the map. Only in `OnPrecache`. |
| `void PrecacheModel(const string &in file)` | Loads a model or sprite (`models/props/box.mdl`). Only in `OnPrecache`. |
| `void PrecacheEntity(const string &in classname)` | Loads what a class needs, so `CreateEntity` and `Give` can use it. Only in `OnPrecache`. |

## The game

| Call | What it does |
|---|---|
| `string Game::MapName()` | The map's name. |
| `string Game::Campaign()` | The campaign's folder. |
| `float Game::Time()` | Seconds of play on this map. |
| `int Game::Difficulty()` | 1 easy, 2 medium, 3 difficult, 4 nightmare. |
| `bool Game::IsCoop()` | More than one player can be in this game. |
| `void Game::ChangeLevel(const string &in map, const string &in landmark = "")` | Goes to another map. With the name of an info_landmark both maps have, the players keep their things and places as with a trigger_changelevel. |
| `void Print(const string &in text)` | A line in the console, for you. |
| `int Random(int from, int to)` | A whole number between the two, both included. |
| `float RandomFloat(float from, float to)` | A number between the two. |

## Vector

| Call | What it does |
|---|---|
| **Vector** `float Length() const` | `Vector(x, y, z)` has x, y and z, and `+`, `-`, `*` and `/`. This is its length. |
| **Vector** `Vector Normalized() const` | The same direction with length 1. |
| **Vector** `float Dot(const Vector &in other) const` | The dot product. |
| **Vector** `string ToString() const` | "x y z", as Hammer writes it. |

## Numbers

AngelScript's own math functions are there too: `sin`, `cos`, `tan`, `asin`, `acos`, `atan`, `atan2`, `sqrt`, `pow`, `log`, `log10`, `ceil`, `floor`, `abs`, `fraction`, for `float` and `double` (angles in radians).
