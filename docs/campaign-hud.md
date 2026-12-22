# Campaign HUD (B623)

A campaign in its own folder can draw a HUD of its own over the game, written in RML and RCSS like its menu ([campaign-menus.md](campaign-menus.md), [rmlui.md](rmlui.md)): health and stamina bars of its own look, an ammo count, a compass, a counter its scripts keep, anything a page can show. It can also take away the parts of Cry of Fear's HUD it replaces. A campaign without one keeps the game's HUD as it is.

The template campaign has one to copy: `sdk/template/rctemplate/resource/rml/hud.rml` and `hud.rcss` ([sdk/template](../sdk/template/README.md)).

## The file

```
cryoffear/custom/<folder>/resource/rml/hud.rml    the page (this name)
cryoffear/custom/<folder>/resource/rml/*.rcss     its style sheets
```

The game loads it when a map of the campaign starts and drops it when the campaign ends. It is drawn in the HUD's own turn: over the world and the weapon, under the subtitles, hints and messages, and under the inventory, notes and every other in-game screen. It takes no mouse or keys. Link the base style sheet, `/resource/rml/rml.rcss`: RmlUi has no default styles, so without it a `div` is inline and its width is ignored. Sizes in `dp` follow the screen's height: 1dp is one pixel of a 1080 line screen. The fonts Inter (`font-weight: 600` for SemiBold) and Liberation Sans (Arial's letter widths, bold too) are always there, and `@font-face` loads the campaign's own as in a menu.

`rc_camphud_reload` in the console reads the page and its style sheets again, to edit them with the game running.

## The data model "hud"

`<body data-model="hud">` gives the page the game's own values, read again for every picture on the player's computer (no network, no delay):

| Name | What it is |
|---|---|
| `health` | Health, 0 to 100. |
| `dead` | True when health is 0. |
| `stamina` | Stamina, 0 to 100. |
| `weapon` | The weapon in hand, by its class name (`weapon_glock`), empty without one. |
| `clip` | The rounds in its clip, -1 for a weapon without one. |
| `ammo` | Its spare ammunition, -1 for a weapon without any (melee). |
| `ammo_max` | The most spare ammunition it can carry, -1 without a weapon. |
| `hud` | False when the game hides its HUD (`hud_draw 0`, the game's own moments without a HUD). |
| `cutscene` | True while the letterbox's black bars are on. |
| `map` | The map's name (`my_map1`). |
| `time` | The game's clock in seconds. |

Use them as in any RmlUi page: `{{ health }}` in text, `data-if="!cutscene"` to show an element only sometimes, `data-style-width="health + '%'"` for a bar, `data-class-low="health < 30"` for a class.

```html
<body data-model="hud" hide="health stamina">
	<div data-if="hud && !cutscene">
		<div class="bar"><div class="fill" data-style-width="health + '%'"></div></div>
		<div data-if="clip >= 0">{{ clip }} / {{ ammo }}</div>
	</div>
</body>
```

## Hiding Cry of Fear's HUD

The body's `hide` attribute names the parts of Cry of Fear's HUD the page takes the place of, separated by spaces:

| Name | What it hides |
|---|---|
| `health` | The health bar. |
| `stamina` | The stamina bar. |
| `ammo` | The ammo display at the bottom right, and the red crosshair, which is drawn with it. |
| `crosshair` | The red crosshair alone. |

The weapon menu, pickups, hints, subtitles and the game's screens stay.

## Values from the scripts

What only the server knows (money, a quest's step, a timer of the map) comes from the campaign's scripts: `SetPageText`, `SetPageRml`, `SetPageClass` and `SetPageAttribute` reach the HUD page's elements by their `id`, as they reach a page opened with `OpenPage` ([scripting.md](scripting.md), Pages). A page opened by the scripts is looked in first, then the HUD.

```angelscript
player.SetPageText("money", "" + Store::GetInt("money"));   // <span id="money"/> in hud.rml
```
