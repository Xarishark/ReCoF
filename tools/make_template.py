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
        # the way back, use only (spawnflags 2), so it is never touched: the game brings the player over a level
        # change only when the new map has a trigger_changelevel back to the old one with the same landmark; without
        # it the player is not restored and the game crashes on the first move
        entity([("classname", "trigger_changelevel"), ("map", "rctemplate1"), ("landmark", "tpl_landmark"),
                ("spawnflags", "2")], [box(-252, -24, 0, -240, 24, 96, TRIGGER)]),
        light(0, 0, 140), light(-160, -160, 140), light(160, 160, 140),
        # a chapter title as the map starts
        entity([("classname", "trigger_auto"), ("target", "tpl_chapter"), ("delay", "1"), ("spawnflags", "1")]),
        entity([("classname", "cof_chapter"), ("targetname", "tpl_chapter"), ("origin", "0 0 64"),
                ("message", "Chapter 2 - The Way Out"), ("noise", "ambience/new_chapter.wav")]),
        entity([("classname", "tape_recorder"), ("origin", "220 -210 0"), ("angles", "0 135 0"),
                ("message", "Template: last room"), ("rendercolor", "0 0 0")]),
        # the end: the button opens a keypad page (scripts/maps/rctemplate2.as, resource/rml/keypad.rml); the right
        # code fires tpl_end, which fades to black, then rolls the credits from txtfiles/tpl_credits.txt
        entity([("classname", "func_button"), ("target", "tpl_keypad"), ("spawnflags", "1"), ("wait", "1"),
                ("speed", "100")], [box(250, -24, 48, 256, 24, 96, BUTTON)]),
        entity([("classname", "trigger_script"), ("targetname", "tpl_keypad"), ("function", "OpenKeypad"),
                ("origin", "48 0 100")]),
        entity([("classname", "multi_manager"), ("targetname", "tpl_end"), ("origin", "0 0 100"),
                ("tpl_fade", "0"), ("tpl_credits", "3")]),
        entity([("classname", "env_fade"), ("targetname", "tpl_fade"), ("origin", "16 0 100"),
                ("rendercolor", "0 0 0"), ("renderamt", "255"), ("duration", "3"), ("holdtime", "60")]),
        entity([("classname", "cof_credits"), ("targetname", "tpl_credits"), ("origin", "32 0 100"),
                ("message", "tpl_credits.txt"), ("iuser1", "15"), ("spawnflags", "4")]),
    ]
    return "\n".join(ents) + "\n"


FILES = {
    "maps/rctemplate.custom": ('"firstmap" "rctemplate1"\n"description" "ReCoF Template"\n"author" "ReCoF"\n'
                               '"version" "1.1"\n"icon" "resource/icon.tga"\n"thumbnail" "resource/thumbnail.png"\n'
                               '"about" "Two small rooms that show the pieces most campaigns use: a save point, a note, a key '
                               'and its door, a monster, a level change, a chapter title, a scripted keypad and an ending. '
                               'The map sources are in sdk/template of the ReCoF repository."\n'),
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
    "notes/tplnote1.txt": "A note from the template\nThe key to the door is in this room.\nPick it up, then use the door.\nThe code for the way out is 1987.\n",
    "txtfiles/tpl_credits.txt": "#ReCoF Template\n\n\nA campaign made from the ReCoF mapper kit.\n\n\n#Made with\n\nCry of Fear by Team Psykskallar\nReCoF\n",
    "resource/rml/menu.rml": '<rml>\n<head>\n\t<title>ReCoF Template</title>\n\t<link type="text/rcss" href="/resource/rml/rml.rcss"/>\n\t<link type="text/rcss" href="menu.rcss"/>\n</head>\n<!-- The campaign\'s own menu (ReCoF B605). The game shows it when the campaign is picked in Custom Campaign, or started\n     from the launcher\'s Campaigns page. "campaign" is the campaign\'s data: title, author, first_map, has_saves and\n     slots (number, used, text), with the settings of docs/rmlui.md. A button runs one action: newgame [1-4],\n     load <1-5>, loadmenu, options, page <file>, music <file>, stopmusic, sound <file>, back, quit. -->\n<body data-model="campaign">\n\t<div id="side">\n\t\t<img id="logo" src="/gfx/vgui/menu_logo.tga"/>\n\t\t<div id="title">{{ title }}</div>\n\t\t<div id="author">by {{ author }}</div>\n\t\t<button onclick="newgame">New game</button>\n\t\t<button data-if="has_saves" onclick="page load.rml">Load game</button>\n\t\t<button onclick="options">Options</button>\n\t\t<button class="dim" onclick="back">Back to ReCoF</button>\n\t</div>\n\t<div id="hint">A menu of the campaign\'s own: resource/rml/menu.rml in its folder.</div>\n</body>\n</rml>\n',
    "resource/rml/load.rml": '<rml>\n<head>\n\t<title>ReCoF Template: load</title>\n\t<link type="text/rcss" href="/resource/rml/rml.rcss"/>\n\t<link type="text/rcss" href="menu.rcss"/>\n</head>\n<!-- A second page of the campaign (page load.rml): its five slots, each loaded by "load <n>". -->\n<body data-model="campaign">\n\t<div id="side">\n\t\t<img id="logo" src="/gfx/vgui/menu_logo.tga"/>\n\t\t<div id="title">Load game</div>\n\t\t<div id="author">{{ title }}</div>\n\t\t<button data-if="slots[0].used" onclick="load 1">1. {{ slots[0].text }}</button>\n\t\t<button data-if="slots[1].used" onclick="load 2">2. {{ slots[1].text }}</button>\n\t\t<button data-if="slots[2].used" onclick="load 3">3. {{ slots[2].text }}</button>\n\t\t<button data-if="slots[3].used" onclick="load 4">4. {{ slots[3].text }}</button>\n\t\t<button data-if="slots[4].used" onclick="load 5">5. {{ slots[4].text }}</button>\n\t\t<button class="dim" onclick="page menu.rml">Back</button>\n\t</div>\n</body>\n</rml>\n',
    "resource/rml/menu.rcss": "/* The template campaign's menu: Cry of Fear's dark look, the menu's logo, Inter (loaded by the game). Sizes in dp:\n   1dp is one line of a 1080 line screen. */\nbody\n{\n\twidth: 100%;\n\theight: 100%;\n\tfont-family: Inter;\n\tfont-size: 18dp;\n\tcolor: #d8d8d8;\n\tbackground-color: #070708;\n}\n\n#side\n{\n\tposition: absolute;\n\tleft: 120dp;\n\ttop: 220dp;\n\twidth: 640dp;\n}\n\n#logo\n{\n\tdisplay: block;\n\twidth: 512dp;\n\theight: 66dp;\n\tmargin-bottom: 30dp;\n}\n\n#title\n{\n\tfont-weight: 600;\n\tfont-size: 34dp;\n\tcolor: #f2f2f2;\n}\n\n#author\n{\n\tcolor: #8c8c93;\n\tmargin-bottom: 36dp;\n}\n\nbutton\n{\n\tdisplay: block;\n\twidth: 520dp;\n\twhite-space: nowrap;\n\toverflow: hidden;\n\theight: 44dp;\n\tline-height: 44dp;\n\tmargin-bottom: 8dp;\n\tpadding-left: 16dp;\n\tfont-weight: 600;\n\tcolor: #d8d8d8;\n\tbackground-color: rgba(30, 30, 34, 200);\n\tborder-left: 3dp transparent;\n}\n\nbutton:hover\n{\n\tcolor: #ffffff;\n\tbackground-color: rgba(120, 16, 20, 220);\n\tborder-left-color: #e2262c;\n}\n\nbutton.dim\n{\n\tmargin-top: 22dp;\n\tcolor: #8c8c93;\n}\n\n#hint\n{\n\tposition: absolute;\n\tleft: 120dp;\n\tbottom: 40dp;\n\tfont-size: 14dp;\n\tcolor: #55555c;\n}\n",
    "scripts/maps/rctemplate2.as": '// The template\'s scripted keypad (ReCoF script API 2: pages). The button of the last room calls OpenKeypad through\n// its trigger_script; the page resource/rml/keypad.rml sends "digit", "clear" and "enter"; the right code fires\n// tpl_end, the ending. A second page, hint.rml, only shows over the game (no cursor) until the keypad is solved.\n#recof_api 2\n\nconst string CODE = "1987";\t// written in the first room\'s note (notes/tplnote1.txt)\nstring g_Typed;\n\nvoid OnPlayerSpawn(Player@ player)\n{\n    if (!Store::GetBool("tpl_solved"))\n        player.OpenPage("hint.rml", false);\n}\n\nvoid OpenKeypad(Player@ who)\n{\n    if (who is null || Store::GetBool("tpl_solved"))\n        return;\n    g_Typed = "";\n    who.OpenPage("keypad.rml");\n    ShowCode(who);\n}\n\nvoid ShowCode(Player@ player)\n{\n    player.SetPageText("display", g_Typed + "----".substr(g_Typed.length()));\n}\n\nvoid OnPage(Player@ player, const string &in name, const string &in value)\n{\n    if (name == "digit" && value.length() == 1 && g_Typed.length() < 4)\n    {\n        g_Typed += value;\n        player.SetPageClass("display", "wrong", false);\n    }\n    else if (name == "clear")\n        g_Typed = "";\n    else if (name == "enter")\n    {\n        if (g_Typed == CODE)\n        {\n            Store::SetBool("tpl_solved", true);\n            player.ClosePage("keypad.rml");\n            player.ClosePage("hint.rml");\n            FireTargets("tpl_end", player);\n            return;\n        }\n        g_Typed = "";\n        player.SetPageClass("display", "wrong", true);\n    }\n    ShowCode(player);\n}\n',
    "resource/rml/keypad.rml": '<rml>\n<head>\n\t<title>Keypad</title>\n\t<link type="text/rcss" href="/resource/rml/rml.rcss"/>\n\t<link type="text/rcss" href="keypad.rcss"/>\n</head>\n<!-- A page of the scripts (ReCoF B606): opened by OpenPage in scripts/maps/rctemplate2.as. Its buttons "send" to the\n     script\'s OnPage; the script writes the code into #display and puts the class "wrong" on it. Escape closes it. -->\n<body>\n\t<div id="pad">\n\t\t<div id="display">----</div>\n\t\t<div class="row"><button onclick="send digit 1">1</button><button onclick="send digit 2">2</button><button onclick="send digit 3">3</button></div>\n\t\t<div class="row"><button onclick="send digit 4">4</button><button onclick="send digit 5">5</button><button onclick="send digit 6">6</button></div>\n\t\t<div class="row"><button onclick="send digit 7">7</button><button onclick="send digit 8">8</button><button onclick="send digit 9">9</button></div>\n\t\t<div class="row"><button class="dim" onclick="send clear">C</button><button onclick="send digit 0">0</button><button class="go" onclick="send enter">OK</button></div>\n\t\t<button id="close" onclick="close">Close</button>\n\t</div>\n</body>\n</rml>\n',
    "resource/rml/hint.rml": '<rml>\n<head>\n\t<title>Hint</title>\n\t<link type="text/rcss" href="/resource/rml/rml.rcss"/>\n\t<link type="text/rcss" href="keypad.rcss"/>\n</head>\n<!-- A page that only shows over the game (OpenPage("hint.rml", false)): no cursor, the game goes on. -->\n<body class="hud">\n\t<div id="hint">The way out needs a code. Maybe the note in the first room...</div>\n</body>\n</rml>\n',
    "resource/rml/hud.rml": '<rml>\n<head>\n\t<title>HUD</title>\n\t<link type="text/rcss" href="/resource/rml/rml.rcss"/>\n\t<link type="text/rcss" href="hud.rcss"/>\n</head>\n<!-- The campaign\'s own HUD (ReCoF B623): drawn over the game while the campaign runs, under the subtitles, hints and\n     in-game screens. The data model "hud" is the game\'s own values, fresh at every picture: health, dead, stamina,\n     weapon, clip, ammo, ammo_max, hud (false when the HUD is hidden), cutscene, map and time (docs/campaign-hud.md).\n     hide= takes away the parts of Cry of Fear\'s HUD this page replaces: health, stamina, ammo, crosshair. A script\n     reaches its elements with SetPageText, SetPageClass and SetPageAttribute, as a page\'s. -->\n<body data-model="hud" hide="health stamina">\n\t<div id="hud" data-if="hud">\n\t\t<div data-if="!cutscene">\n\t\t\t<div id="bars">\n\t\t\t\t<div class="bar"><div class="fill health" data-style-width="health + \'%\'"></div></div>\n\t\t\t\t<div class="bar"><div class="fill stamina" data-style-width="stamina + \'%\'"></div></div>\n\t\t\t</div>\n\t\t\t<div id="ammo" data-if="clip >= 0 && ammo >= 0"><span id="clip">{{ clip }}</span> / {{ ammo }}</div>\n\t\t</div>\n\t</div>\n</body>\n</rml>\n',
    "resource/rml/hud.rcss": '/* The template\'s HUD page. Sizes in dp: 1dp is one line of a 1080 line screen. Fonts the game has: Inter and\n   Liberation Sans (Arial\'s letter widths). */\nbody\n{\n\twidth: 100%;\n\theight: 100%;\n\tfont-family: Inter;\n\tfont-size: 20dp;\n\tcolor: #e8e8e8;\n}\n\n#bars\n{\n\tposition: absolute;\n\tleft: 40dp;\n\tbottom: 40dp;\n\twidth: 260dp;\n}\n\n.bar\n{\n\theight: 12dp;\n\tmargin-top: 8dp;\n\tbackground-color: rgba(0, 0, 0, 150);\n\tborder: 1dp rgba(255, 255, 255, 40);\n}\n\n.fill\n{\n\theight: 100%;\n}\n\n.health\n{\n\tbackground-color: #b3161c;\n}\n\n.stamina\n{\n\tbackground-color: #3f6fb0;\n}\n\n#ammo\n{\n\tposition: absolute;\n\tleft: 40dp;\n\tbottom: 84dp;\n\tfont-family: "Liberation Sans";\n\tfont-size: 24dp;\n\tcolor: #c8c8c8;\n}\n\n#clip\n{\n\tfont-size: 40dp;\n\tfont-weight: bold;\n\tcolor: #f2f2f2;\n}\n',
    "resource/rml/keypad.rcss": "/* The template's keypad and hint pages. Sizes in dp: 1dp is one line of a 1080 line screen. */\nbody\n{\n\twidth: 100%;\n\theight: 100%;\n\tfont-family: Inter;\n\tfont-size: 20dp;\n\tcolor: #d8d8d8;\n\tbackground-color: rgba(0, 0, 0, 120);\n}\n\nbody.hud\n{\n\tbackground-color: transparent;\n}\n\n#pad\n{\n\tposition: absolute;\n\tleft: 50%;\n\ttop: 50%;\n\twidth: 300dp;\n\tmargin-left: -150dp;\n\tmargin-top: -230dp;\n\tpadding: 18dp;\n\tbackground-color: rgba(18, 18, 20, 240);\n\tborder: 1dp #3a3a40;\n}\n\n#display\n{\n\theight: 56dp;\n\tline-height: 56dp;\n\tmargin-bottom: 14dp;\n\ttext-align: center;\n\tfont-size: 34dp;\n\tfont-weight: 600;\n\tletter-spacing: 10dp;\n\tcolor: #e8e8e8;\n\tbackground-color: #0b0b0c;\n\tborder: 1dp #2a2a2e;\n}\n\n#display.wrong\n{\n\tcolor: #ff4040;\n\tborder-color: #a5141a;\n}\n\n.row\n{\n\tdisplay: block;\n\theight: 64dp;\n\tmargin-bottom: 8dp;\n}\n\n.row button\n{\n\tdisplay: inline-block;\n\tbox-sizing: border-box;\n\twidth: 92dp;\n\theight: 64dp;\n\tline-height: 64dp;\n\tmargin-right: 12dp;\n\ttext-align: center;\n\tfont-weight: 600;\n\tfont-size: 24dp;\n\tbackground-color: #1f1f23;\n\tborder: 1dp #3a3a40;\n}\n\n.row button:last-child\n{\n\tmargin-right: 0;\n}\n\n.row button:hover\n{\n\tbackground-color: #2c2c32;\n\tcolor: #ffffff;\n}\n\n.row button.go\n{\n\tbackground-color: #a5141a;\n\tborder-color: #c4161c;\n}\n\n.row button.dim\n{\n\tcolor: #8c8c93;\n}\n\n#close\n{\n\tdisplay: block;\n\theight: 36dp;\n\tline-height: 36dp;\n\tmargin-top: 6dp;\n\ttext-align: center;\n\tfont-size: 16dp;\n\tcolor: #8c8c93;\n}\n\n#hint\n{\n\tposition: absolute;\n\tright: 40dp;\n\ttop: 40dp;\n\twidth: 420dp;\n\tpadding: 14dp 18dp;\n\tfont-size: 17dp;\n\tcolor: #c8c8c8;\n\tbackground-color: rgba(10, 10, 12, 180);\n\tborder-left: 3dp #c4161c;\n}\n",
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
| A level change | `trigger_changelevel` (`map`, `landmark`) and an `info_landmark` of the same name in both maps, and in the next map a `trigger_changelevel` back to the first with the same landmark: the game brings the player over only then. When the player must not go back, make that one use only (spawnflags 2), as here. |
| A chapter title | `trigger_auto` fires a `cof_chapter` (`message`, `noise`) as the map starts. |
| Its place in the list | `maps/rctemplate.custom` gives an `icon` (`resource/icon.tga`, square), a `thumbnail` (`resource/thumbnail.png`, 16:9), an `about` text and a `version`, which the Custom Campaign browser shows beside the title and author. Pictures can be TGA, PNG, JPG or BMP. |\n| Its own menu | `resource/rml/menu.rml` (and `load.rml`, `menu.rcss`): the game shows it when the campaign is picked, instead of the difficulty screen. Its buttons run the actions of docs/campaign-menus.md; `{{ title }}`, `{{ slots[0].text }}` and the rest come from the data model `campaign`. |\n| A scripted keypad | In the last room the button calls `OpenKeypad` of `scripts/maps/rctemplate2.as` through a `trigger_script`. The script opens `resource/rml/keypad.rml` for the player; its buttons `send` digits to the script's `OnPage`, which writes the code on the page (`SetPageText`), marks a wrong one (`SetPageClass`) and fires the ending for the right one (1987, in the first room's note). `hint.rml` only shows over the game (`OpenPage("hint.rml", false)`) until then. See docs/scripting.md, Pages. |
| Its own HUD | `resource/rml/hud.rml` (and `hud.rcss`): a page the game draws over the play while the campaign runs, here health and stamina bars and an ammo count. Its data model `hud` has the game's own values at every picture (`{{ health }}`, `{{ stamina }}`, `{{ clip }}`, `{{ ammo }}` and more), and `<body hide="health stamina">` takes Cry of Fear's own bars away. See docs/campaign-hud.md. |
| The ending | `tpl_end`, fired by the script, is a `multi_manager`: an `env_fade` to black, then `cof_credits`, which rolls `txtfiles/tpl_credits.txt` (spawnflag 4: the credits with the player's statistics after them; iuser1 is the scroll speed). Never set spawnflag 1 on the one that starts the credits: the client takes it as the message that hides them (the original maps' `scrolltextoff`). |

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
    # B615: the pictures the Custom Campaign browser shows (the .custom file's icon and thumbnail)
    for name in ("icon.tga", "thumbnail.png"):
        shutil.copy(os.path.join(ROOT, "tools", "template_assets", name), os.path.join(CAMPAIGN, "resource", name))
    open(os.path.join(OUT, "README.md"), "w", newline="\r\n").write(README)
    print("wrote %s" % OUT)


if __name__ == "__main__":
    main()
