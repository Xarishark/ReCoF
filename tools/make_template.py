"""ReCoF (B604): builds the template campaign of the mapper kit, sdk/template/rctemplate, a campaign folder that goes
into cryoffear/custom as it is, and its map sources, sdk/template/mapsrc/*.map (Valve 220, for J.A.C.K. or Hammer).

    python tools/make_template.py [--compilers I:/Tools/sdhlt/sdhlt-v1.3.1/tools/Win64] [--wads dist/cryoffear]

Two small maps made here from boxes, with the pieces a campaign uses, set up as the game's own SDK sample
(c_sdkmap1, c_sdkmap2) sets them up:
  rctemplate1: the start, a save point (tape_recorder), a note on the wall (func_button and cof_document), a key on
               the floor (item_key with its own inventoryitems file), a door it opens (inter_door with lockedby and
               an inter_door_exit on the other side), a monster (monster_slower), a level change
               (trigger_changelevel and info_landmark)
  rctemplate2: a chapter title at the start (trigger_auto and cof_chapter), a save point, and a button that ends the
               campaign: a fade to black, then the credits (cof_credits) from the campaign's own text
Only the base game's textures, models, sounds and pictures are named; the campaign's own files are text.
The maps are compiled with SDHLT (hlcsg, hlbsp, hlvis, hlrad) against the game's WADs, which are not copied.
"""
import argparse
import os
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "sdk", "template")
CAMPAIGN = os.path.join(OUT, "rctemplate")
WADS = ["cof3.wad", "cofreal22.wad", "zhlt.wad"]

WALL, FLOOR, CEIL = "c3_wall1", "c3_woodfloor", "c_ceil1"
DOOR, NOTE, BUTTON, TRIGGER = "c3_door1", "c3_benchwood", "c3_metal1", "AAATRIGGER"


def face(p1, p2, p3, tex, u, v):
    return "( %d %d %d ) ( %d %d %d ) ( %d %d %d ) %s [ %d %d %d 0 ] [ %d %d %d 0 ] 0 1 1" % (
        *p1, *p2, *p3, tex, *u, *v)


def box(x1, y1, z1, x2, y2, z2, tex, top=None, bottom=None):
    """An axis-aligned brush, its faces in the order Hammer writes a block."""
    top = top or tex
    bottom = bottom or tex
    return "\n".join(["{",
        face((x1, y2, z2), (x2, y2, z2), (x2, y1, z2), top, (1, 0, 0), (0, -1, 0)),
        face((x1, y1, z1), (x2, y1, z1), (x2, y2, z1), bottom, (1, 0, 0), (0, -1, 0)),
        face((x1, y2, z2), (x1, y1, z2), (x1, y1, z1), tex, (0, 1, 0), (0, 0, -1)),
        face((x2, y2, z1), (x2, y1, z1), (x2, y1, z2), tex, (0, 1, 0), (0, 0, -1)),
        face((x2, y2, z2), (x1, y2, z2), (x1, y2, z1), tex, (1, 0, 0), (0, 0, -1)),
        face((x2, y1, z1), (x1, y1, z1), (x1, y1, z2), tex, (1, 0, 0), (0, 0, -1)),
        "}"])


def room(x1, y1, x2, y2, height=160, t=16):
    """A closed room: its inside from (x1, y1, 0) to (x2, y2, height), walls t thick."""
    return [
        box(x1 - t, y1 - t, -t, x2 + t, y2 + t, 0, WALL, top=FLOOR),
        box(x1 - t, y1 - t, height, x2 + t, y2 + t, height + t, WALL, bottom=CEIL),
        box(x1 - t, y1 - t, 0, x1, y2 + t, height, WALL),
        box(x2, y1 - t, 0, x2 + t, y2 + t, height, WALL),
        box(x1, y1 - t, 0, x2, y1, height, WALL),
        box(x1, y2, 0, x2, y2 + t, height, WALL),
    ]


def entity(keys, brushes=()):
    lines = ["{"] + ['"%s" "%s"' % kv for kv in keys] + list(brushes) + ["}"]
    return "\n".join(lines)


def light(x, y, z, value="255 226 190 220"):
    return entity([("classname", "light"), ("origin", "%d %d %d" % (x, y, z)), ("_light", value)])


def worldspawn(wads, message, brushes):
    return entity([("classname", "worldspawn"), ("wad", ";".join(wads)), ("mapversion", "220"),
                   ("message", message)], brushes)


def map1(wads):
    # room A: the start; room B: the monster and the way out (separate boxes: CoF's doors move the player)
    world = room(-256, -256, 256, 256) + room(768, -256, 1280, 256)
    ents = [
        worldspawn(wads, "ReCoF template 1", world),
        entity([("classname", "info_player_start"), ("origin", "-160 -160 36"), ("angles", "0 45 0")]),
        light(0, 0, 140), light(-160, 160, 140), light(160, -160, 140),
        light(1024, 0, 140), light(1180, 160, 140),
        # a save point
        entity([("classname", "tape_recorder"), ("origin", "-220 210 0"), ("angles", "0 -45 0"),
                ("message", "Template: first room"), ("rendercolor", "0 0 0")]),
        # a note: the button on the wall opens the document
        entity([("classname", "func_button"), ("target", "tpl_note"), ("spawnflags", "1"), ("wait", "3"),
                ("speed", "100")], [box(-40, 250, 56, 40, 256, 104, NOTE)]),
        entity([("classname", "cof_document"), ("origin", "0 230 80"), ("targetname", "tpl_note"),
                ("label", "gfx/vgui/notes/mysecretnote1.tga"), ("turnsound", "notes/note_turn1.wav"),
                ("note1", "tplnote1.txt"), ("page1", "apnote1")]),
        # the key: its inventory item is the campaign's own inventoryitems/tpl_key.txt
        entity([("classname", "item_key"), ("origin", "170 170 0"), ("angles", "0 30 0"), ("targetname", "tpl_key"),
                ("model", "models/items/nyckel1.mdl"), ("message", "inventoryitems/tpl_key.txt"),
                ("customsound", "buttons/button5.wav")]),
        # the door it opens: lockedby is the key's map_name
        entity([("classname", "inter_door"), ("target", "tpl_exit_b"), ("lockedby", "tpl_key"),
                ("lockedmsg", "Locked. The key is somewhere in this room."), ("unlockedmsg", "You unlocked the door."),
                ("lockedsnd", "buttons/latchlocked2.wav"), ("unlockedsnd", "buttons/latchunlocked1.wav"),
                ("opensound", "doors/doormove1.wav"), ("closesound", "doors/doorstop1.wav"), ("doortype", "0"),
                ("musicfadein", "2"), ("musicfadeout", "2"), ("rendermode", "4"), ("renderamt", "255"),
                ("rendercolor", "0 0 0")], [box(250, -40, 0, 256, 40, 112, DOOR)]),
        entity([("classname", "inter_door_exit"), ("targetname", "tpl_exit_b"), ("origin", "820 0 8"),
                ("angles", "0 0 0")]),
        # and back
        entity([("classname", "inter_door"), ("target", "tpl_exit_a"), ("opensound", "doors/doormove1.wav"),
                ("closesound", "doors/doorstop1.wav"), ("doortype", "0"), ("rendermode", "4"), ("renderamt", "255"),
                ("rendercolor", "0 0 0")], [box(768, -40, 0, 774, 40, 112, DOOR)]),
        entity([("classname", "inter_door_exit"), ("targetname", "tpl_exit_a"), ("origin", "200 0 8"),
                ("angles", "0 180 0")]),
        # a monster
        entity([("classname", "monster_slower"), ("origin", "1120 160 1"), ("angles", "0 200 0")]),
        # the level change: walk into the east end
        entity([("classname", "trigger_changelevel"), ("map", "rctemplate2"), ("landmark", "tpl_landmark")],
               [box(1216, -64, 0, 1264, 64, 128, TRIGGER)]),
        entity([("classname", "info_landmark"), ("targetname", "tpl_landmark"), ("origin", "1240 0 64")]),
    ]
    return "\n".join(ents) + "\n"


def map2(wads):
    world = room(-256, -256, 256, 256)
    ents = [
        worldspawn(wads, "ReCoF template 2", world),
        # for `map rctemplate2` alone; from the level change the player arrives by the landmark
        entity([("classname", "info_player_start"), ("origin", "-180 0 36"), ("angles", "0 0 0")]),
        entity([("classname", "info_landmark"), ("targetname", "tpl_landmark"), ("origin", "-180 0 64")]),
        light(0, 0, 140), light(-160, -160, 140), light(160, 160, 140),
        # a chapter title as the map starts
        entity([("classname", "trigger_auto"), ("target", "tpl_chapter"), ("delay", "1"), ("spawnflags", "1")]),
        entity([("classname", "cof_chapter"), ("targetname", "tpl_chapter"), ("origin", "0 0 64"),
                ("message", "Chapter 2 - The Way Out"), ("noise", "ambience/new_chapter.wav")]),
        entity([("classname", "tape_recorder"), ("origin", "220 -210 0"), ("angles", "0 135 0"),
                ("message", "Template: last room"), ("rendercolor", "0 0 0")]),
        # the end: the button fades to black, then the credits roll from txtfiles/tpl_credits.txt
        entity([("classname", "func_button"), ("target", "tpl_end"), ("spawnflags", "1"), ("wait", "-1"),
                ("speed", "100")], [box(250, -24, 48, 256, 24, 96, BUTTON)]),
        entity([("classname", "multi_manager"), ("targetname", "tpl_end"), ("origin", "0 0 100"),
                ("tpl_fade", "0"), ("tpl_credits", "3")]),
        entity([("classname", "env_fade"), ("targetname", "tpl_fade"), ("origin", "16 0 100"),
                ("rendercolor", "0 0 0"), ("renderamt", "255"), ("duration", "3"), ("holdtime", "60")]),
        entity([("classname", "cof_credits"), ("targetname", "tpl_credits"), ("origin", "32 0 100"),
                ("message", "tpl_credits.txt"), ("iuser1", "15"), ("spawnflags", "5")]),
    ]
    return "\n".join(ents) + "\n"


FILES = {
    "maps/rctemplate.custom": '"firstmap" "rctemplate1"\n"description" "ReCoF Template"\n"author" "ReCoF"\n',
    "inventoryitems/tpl_key.txt": "\n".join([
        '"map_name"', "{", '\tdata\t"tpl_key"', "}", "",
        '"nice_name"', "{", '\tdata\t"Template key"', "}", "",
        '"classname"', "{", '\tdata\t"item_key"', "}", "",
        '"inventory_picture"', "{", '\tdata\t"gfx/vgui/items/apartmentkey/640_apartmentkey_slot.tga"', "}", "",
        '"quick_picture"', "{", '\tdata\t"gfx/vgui/items/apartmentkey/640_apartmentkey_slot.tga"', "}", "",
        '"3dmdl"', "{", '\tdata\t"models/items/nyckel12.mdl"', "}", "",
        '"check_picture"', "{", '\tdata\t"gfx/vgui/items/apartmentkey/640_apartmentkey_check.tga"', "}", "",
        '"pickup_sound"', "{", '\tdata\t"buttons/button5.wav"', "}", "",
        '"droppable"', "{", '\tdata\t"1"', "}", ""]),
    "notes/tplnote1.txt": "A note from the template\nThe key to the door is in this room.\nPick it up, then use the door.\n",
    "txtfiles/tpl_credits.txt": "#ReCoF Template\n\n\nA campaign made from the ReCoF mapper kit.\n\n\n#Made with\n\nCry of Fear by Team Psykskallar\nReCoF\n",
    "resource/rml/menu.rml": '<rml>\n<head>\n\t<title>ReCoF Template</title>\n\t<link type="text/rcss" href="/resource/rml/rml.rcss"/>\n\t<link type="text/rcss" href="menu.rcss"/>\n</head>\n<!-- The campaign\'s own menu (ReCoF B605). The game shows it when the campaign is picked in Custom Campaign, or started\n     from the launcher\'s Campaigns page. "campaign" is the campaign\'s data: title, author, first_map, has_saves and\n     slots (number, used, text), with the settings of docs/rmlui.md. A button runs one action: newgame [1-4],\n     load <1-5>, loadmenu, options, page <file>, music <file>, stopmusic, sound <file>, back, quit. -->\n<body data-model="campaign">\n\t<div id="side">\n\t\t<img id="logo" src="/gfx/vgui/menu_logo.tga"/>\n\t\t<div id="title">{{ title }}</div>\n\t\t<div id="author">by {{ author }}</div>\n\t\t<button onclick="newgame">New game</button>\n\t\t<button data-if="has_saves" onclick="page load.rml">Load game</button>\n\t\t<button onclick="options">Options</button>\n\t\t<button class="dim" onclick="back">Back to ReCoF</button>\n\t</div>\n\t<div id="hint">A menu of the campaign\'s own: resource/rml/menu.rml in its folder.</div>\n</body>\n</rml>\n',
    "resource/rml/load.rml": '<rml>\n<head>\n\t<title>ReCoF Template: load</title>\n\t<link type="text/rcss" href="/resource/rml/rml.rcss"/>\n\t<link type="text/rcss" href="menu.rcss"/>\n</head>\n<!-- A second page of the campaign (page load.rml): its five slots, each loaded by "load <n>". -->\n<body data-model="campaign">\n\t<div id="side">\n\t\t<img id="logo" src="/gfx/vgui/menu_logo.tga"/>\n\t\t<div id="title">Load game</div>\n\t\t<div id="author">{{ title }}</div>\n\t\t<button data-if="slots[0].used" onclick="load 1">1. {{ slots[0].text }}</button>\n\t\t<button data-if="slots[1].used" onclick="load 2">2. {{ slots[1].text }}</button>\n\t\t<button data-if="slots[2].used" onclick="load 3">3. {{ slots[2].text }}</button>\n\t\t<button data-if="slots[3].used" onclick="load 4">4. {{ slots[3].text }}</button>\n\t\t<button data-if="slots[4].used" onclick="load 5">5. {{ slots[4].text }}</button>\n\t\t<button class="dim" onclick="page menu.rml">Back</button>\n\t</div>\n</body>\n</rml>\n',
    "resource/rml/menu.rcss": "/* The template campaign's menu: Cry of Fear's dark look, the menu's logo, Inter (loaded by the game). Sizes in dp:\n   1dp is one line of a 1080 line screen. */\nbody\n{\n\twidth: 100%;\n\theight: 100%;\n\tfont-family: Inter;\n\tfont-size: 18dp;\n\tcolor: #d8d8d8;\n\tbackground-color: #070708;\n}\n\n#side\n{\n\tposition: absolute;\n\tleft: 120dp;\n\ttop: 220dp;\n\twidth: 640dp;\n}\n\n#logo\n{\n\tdisplay: block;\n\twidth: 512dp;\n\theight: 66dp;\n\tmargin-bottom: 30dp;\n}\n\n#title\n{\n\tfont-weight: 600;\n\tfont-size: 34dp;\n\tcolor: #f2f2f2;\n}\n\n#author\n{\n\tcolor: #8c8c93;\n\tmargin-bottom: 36dp;\n}\n\nbutton\n{\n\tdisplay: block;\n\twidth: 520dp;\n\twhite-space: nowrap;\n\toverflow: hidden;\n\theight: 44dp;\n\tline-height: 44dp;\n\tmargin-bottom: 8dp;\n\tpadding-left: 16dp;\n\tfont-weight: 600;\n\tcolor: #d8d8d8;\n\tbackground-color: rgba(30, 30, 34, 200);\n\tborder-left: 3dp transparent;\n}\n\nbutton:hover\n{\n\tcolor: #ffffff;\n\tbackground-color: rgba(120, 16, 20, 220);\n\tborder-left-color: #e2262c;\n}\n\nbutton.dim\n{\n\tmargin-top: 22dp;\n\tcolor: #8c8c93;\n}\n\n#hint\n{\n\tposition: absolute;\n\tleft: 120dp;\n\tbottom: 40dp;\n\tfont-size: 14dp;\n\tcolor: #55555c;\n}\n",
    "skill.cfg": "// The campaign's own difficulty values: only sk_ lines are read (ReCoF B601).\n// The slowers (sk_zombie) are a little tougher here than in the main game.\nsk_zombie_health1\t\"30\"\nsk_zombie_health2\t\"55\"\nsk_zombie_health3\t\"90\"\nsk_zombie_health4\t\"130\"\n",
}

README = """# ReCoF template campaign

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
| A level change | `trigger_changelevel` (`map`, `landmark`) and an `info_landmark` of the same name in both maps. |
| A chapter title | `trigger_auto` fires a `cof_chapter` (`message`, `noise`) as the map starts. |
| Its own menu | `resource/rml/menu.rml` (and `load.rml`, `menu.rcss`): the game shows it when the campaign is picked, instead of the difficulty screen. Its buttons run the actions of docs/campaign-menus.md; `{{ title }}`, `{{ slots[0].text }}` and the rest come from the data model `campaign`. |\n| The ending | A `func_button` fires a `multi_manager`: an `env_fade` to black, then `cof_credits`, which rolls `txtfiles/tpl_credits.txt` (spawnflag 1: no main game unlocks, 4: the credits with the player's statistics). |

## Checklist for a campaign of your own

1. A folder of your own name in `cryoffear/custom/`, laid out like `cryoffear/`.
2. `maps/<name>.custom` with `firstmap`, `description` and `author`.
3. Your own text files (notes, items, credits, subtitles) with names no other campaign is likely to use.
4. `rc_campaign_check <folder>`: nothing missing, and only the game files you mean to replace.
5. Play it through from New Game, with a save and a load on each map.
6. Zip the folder for players: they extract it into `cryoffear/custom/`, or install it with the ReCoF Launcher's Campaigns page.
"""


def compile_map(tools, work, name):
    exe = {k: os.path.join(tools, "sd%s_x64.exe" % k) for k in ("HLCSG", "HLBSP", "HLVIS", "HLRAD")}
    steps = [[exe["HLCSG"], name], [exe["HLBSP"], name], [exe["HLVIS"], "-fast", name], [exe["HLRAD"], "-extra", name]]
    for cmd in steps:
        r = subprocess.run(cmd, cwd=work, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace")
        log = r.stdout
        bad = [l for l in log.splitlines() if "Error" in l or "LEAK" in l.upper() or "Warning: map" in l]
        if r.returncode or bad:
            print("\n".join(log.splitlines()[-30:]))
            sys.exit("%s failed on %s" % (os.path.basename(cmd[0]), name))
    return os.path.join(work, name + ".bsp")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--compilers", default="I:/Tools/sdhlt/sdhlt-v1.3.1/tools/Win64")
    ap.add_argument("--wads", default=os.path.join(ROOT, "dist", "cryoffear"))
    a = ap.parse_args()
    wads = [os.path.join(os.path.abspath(a.wads), w) for w in WADS]
    for w in wads:
        if not os.path.exists(w):
            sys.exit("no %s: --wads names the game's cryoffear folder" % w)

    work = os.path.join(ROOT, "build", "template")
    if os.path.isdir(work):
        shutil.rmtree(work)
    os.makedirs(work)
    if os.path.isdir(OUT):
        shutil.rmtree(OUT)
    os.makedirs(os.path.join(OUT, "mapsrc"))
    for name, make in (("rctemplate1", map1), ("rctemplate2", map2)):
        # the build's copy names the WADs by their full path, the shipped source by name alone
        open(os.path.join(work, name + ".map"), "w", newline="\n").write(make(wads))
        open(os.path.join(OUT, "mapsrc", name + ".map"), "w", newline="\r\n").write(make(WADS))
        bsp = compile_map(a.compilers, work, name)
        os.makedirs(os.path.join(CAMPAIGN, "maps"), exist_ok=True)
        shutil.copy(bsp, os.path.join(CAMPAIGN, "maps", name + ".bsp"))
        print("compiled %s.bsp (%d KB)" % (name, os.path.getsize(bsp) // 1024))
    for rel, text in FILES.items():
        path = os.path.join(CAMPAIGN, *rel.split("/"))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        open(path, "w", newline="\r\n").write(text)
    open(os.path.join(OUT, "README.md"), "w", newline="\r\n").write(README)
    print("wrote %s" % OUT)


if __name__ == "__main__":
    main()
