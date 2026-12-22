# Campaign menus (B605)

A campaign in its own folder can have a main menu of its own, written in RML and RCSS (the HTML and CSS of game interfaces, drawn by RmlUi: [rmlui.md](rmlui.md)). The game shows it when the player picks the campaign in Custom Campaign, or starts it from the ReCoF Launcher's Campaigns page, in place of the difficulty screen. A campaign without one works as before.

The template campaign has one to copy: `sdk/template/rctemplate/resource/rml` ([sdk/template](../sdk/template/README.md)).

## Files

```
cryoffear/custom/<folder>/resource/rml/menu.rml    the first page (this name)
cryoffear/custom/<folder>/resource/rml/*.rml       other pages, opened with "page <file>"
cryoffear/custom/<folder>/resource/rml/*.rcss      style sheets
```

While the menu shows, every file a page names is looked for in the campaign's folder first, then in the game's: `/gfx/vgui/menu_logo.tga` is the campaign's own copy if it has one, else the game's. The game's base style sheet is `/resource/rml/rml.rcss` (link it: RmlUi has no default styles), and the Inter font is loaded (`font-family: Inter`, `font-weight: 600` for SemiBold). Music and sounds are the campaign's first too (`mp3/` and `sound/`).

## Fonts

The Inter font of ReCoF's menus is always there (`font-family: Inter`, `font-weight: 600` for SemiBold). A campaign's own font goes in its folder and is loaded by a style sheet:

```css
@font-face { font-family: "Old Typewriter"; src: resource/rml/fonts/OldTypewriter.ttf; }
h1 { font-family: "Old Typewriter"; }
```

The `src` path is from the campaign folder's top (as from the game folder), not from the style sheet; the campaign's copy is read first. A font stays loaded until the game quits. The same works in the scripts' pages ([scripting.md](scripting.md), Pages).

## Actions

A button's `onclick` (or any event attribute, `onload` on the body included) is one action. Nothing else runs: a campaign page cannot run console commands.

| Action | What it does |
|---|---|
| `newgame` | The game's difficulty screen, for this campaign. |
| `newgame 1` to `newgame 4` | A new game of the campaign at once: 1 easy, 2 normal, 3 hard, 4 nightmare. |
| `load 1` to `load 5` | Loads that slot of the campaign's own saves, if it has one. |
| `loadmenu` | The game's Load screen with the campaign's slots. |
| `options` | The game's options. |
| `page <file>` | Another page of the campaign's `resource/rml` folder, in place of this one. |
| `music <file>` | Plays `mp3/<file>` in a loop (the campaign's first). |
| `stopmusic` | Fades the music out. |
| `sound <file>` | Plays `sound/<file>` once. |
| `back` | Back to ReCoF's menu. Escape opens the game's Escape menu, as on ReCoF's menu, and the page goes back to ReCoF's menu behind it. |
| `quit` | Quits the game. |

An action the game does not know is written to the console.

## The data model "campaign"

Put `data-model="campaign"` on the `body`. Values a page can show with `{{ ... }}` or test with `data-if`:

| Name | What it holds |
|---|---|
| `title`, `author` | The `.custom` file's `description` and `author`. |
| `folder`, `first_map` | The campaign's folder and first map. |
| `has_saves` | Whether any of its five slots holds a save. |
| `slots` | Its five slots, each with `number` (1 to 5), `used` and `text` (the place and the date, as the Load screen shows them): `{{ slots[0].text }}`, `data-if="slots[2].used"`, or `data-for="s : slots"`. |
| `sensitivity`, `volume`, `music` ... | The same settings as `rml_demo`'s page (see [rmlui.md](rmlui.md)), for sliders and checkboxes. |

## Testing

- `rc_campaign_menu <folder>` in the console opens a campaign's menu (from ReCoF's main menu), as the launcher's Play does.
- `rml_reload` reads the open page and its style sheets again after an edit; `rml_debug` shows RmlUi's debugger.
- `python tools/rml_preview.py resource/rml/menu.rml menu.png --roots "<campaign folder>;tools/dist_extra/cryoffear;dist/cryoffear"` draws a page into a picture without the game (with sample values for the campaign).

## What a menu cannot do

- Run console commands, change other settings than the ones listed, or read files outside the campaign's and the game's folders.
- Draw gradients, shadows or shaped clipping (the GL2 limits of [rmlui.md](rmlui.md)); pictures and RCSS animations work.
