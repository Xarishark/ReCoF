# ReCoF template campaign

A campaign made of two small rooms that shows the pieces most campaigns use. Copy the folder `rctemplate` into
`cryoffear/custom/`, then pick "ReCoF Template" in the game's Custom Campaign list, or type `rc_campaign rctemplate`
and `map rctemplate1` in the console. The guide is docs/campaigns.md of the ReCoF repository.

The map sources are in `mapsrc/` (Valve 220 .map files: open them in J.A.C.K. or Hammer with `sdk/cryoffear.fgd`).
They were made by `tools/make_template.py`, which also compiles them; any compiler works (the WADs they use are the
game's `cof3.wad`, `cofreal22.wad` and `zhlt.wad`).

## What is in it

| Piece | How it is made |
|---|---|
| The start | `info_player_start` in the first room. |
| A save point | `tape_recorder`; its `message` is the place's name in the save list. |
| A note | A `func_button` on the wall targets a `cof_document`: `note1` is the text file in `notes/` (a short name: the game keeps 15 characters), `page1` the paper's picture, `label` the picture in the inventory. |
| A key | `item_key`: `model` is what lies on the floor, `message` its inventory file (`inventoryitems/tpl_key.txt`, the campaign's own: its `map_name` is what doors ask for). |
| A locked door | `inter_door`: a brush on the wall that moves the player to its `target`, an `inter_door_exit` on the other side, `lockedby` the key's `map_name`. |
| A monster | `monster_slower`; `skill.cfg` makes slowers tougher in this campaign. |
| A level change | `trigger_changelevel` (`map`, `landmark`) and an `info_landmark` of the same name in both maps, and in the next map a `trigger_changelevel` back to the first with the same landmark: the game brings the player over only then. When the player must not go back, make that one use only (spawnflags 2), as here. |
| A chapter title | `trigger_auto` fires a `cof_chapter` (`message`, `noise`) as the map starts. |
| Its place in the list | `maps/rctemplate.custom` gives an `icon` (`resource/icon.tga`, square), a `thumbnail` (`resource/thumbnail.png`, 16:9), an `about` text and a `version`, which the Custom Campaign browser shows beside the title and author. Pictures can be TGA, PNG, JPG or BMP. |
| Its own menu | `resource/rml/menu.rml` (and `load.rml`, `menu.rcss`): the game shows it when the campaign is picked, instead of the difficulty screen. Its buttons run the actions of docs/campaign-menus.md; `{{ title }}`, `{{ slots[0].text }}` and the rest come from the data model `campaign`. |
| A scripted keypad | In the last room the button calls `OpenKeypad` of `scripts/maps/rctemplate2.as` through a `trigger_script`. The script opens `resource/rml/keypad.rml` for the player; its buttons `send` digits to the script's `OnPage`, which writes the code on the page (`SetPageText`), marks a wrong one (`SetPageClass`) and fires the ending for the right one (1987, in the first room's note). `hint.rml` only shows over the game (`OpenPage("hint.rml", false)`) until then. See docs/scripting.md, Pages. |
| Its own HUD | `resource/rml/hud.rml` (and `hud.rcss`): a page the game draws over the play while the campaign runs, here health and stamina bars and an ammo count. Its data model `hud` has the game's own values at every picture (`{{ health }}`, `{{ stamina }}`, `{{ clip }}`, `{{ ammo }}` and more), and `<body hide="health stamina">` takes Cry of Fear's own bars away. See docs/campaign-hud.md. |
| The ending | `tpl_end`, fired by the script, is a `multi_manager`: an `env_fade` to black, then `cof_credits`, which rolls `txtfiles/tpl_credits.txt` (spawnflag 4: the credits with the player's statistics after them; iuser1 is the scroll speed). Never set spawnflag 1 on the one that starts the credits: the client takes it as the message that hides them (the original maps' `scrolltextoff`). |

## Checklist for a campaign of your own

1. A folder of your own name in `cryoffear/custom/`, laid out like `cryoffear/`.
2. `maps/<name>.custom` with `firstmap`, `description` and `author`.
3. Your own text files (notes, items, credits, subtitles) with names no other campaign is likely to use.
4. `rc_campaign_check <folder>`: nothing missing, and only the game files you mean to replace.
5. Play it through from New Game, with a save and a load on each map.
6. Zip the folder for players: they extract it into `cryoffear/custom/`, or install it with the ReCoF Launcher's Campaigns page.
