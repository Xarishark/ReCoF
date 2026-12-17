"""Makes a small campaign that shows the scripts at work (B593), to play: custom/scripttest in a copy of the game.

Usage:
  python tools/script_test/make_campaign.py [<game folder>]     default: dist

Its two maps are Cry of Fear's own SDK maps (c_sdkmap1, c_sdkmap2), copied from that game folder under other names, with a
trigger_script. The door that never opens in c_sdkmap1's corridor, opposite the one that asks for an ending, becomes the
button that fires it. Nothing of the game is in the repository.
"""
import os
import shutil
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
MAPS = [(b"c_sdkmap1", b"c_rctest1"), (b"c_sdkmap2", b"c_rctest2")]
BUTTON = b'{\n"classname" "func_button"\n"model" "*7"\n"target" "lever"\n"spawnflags" "1"\n"wait" "1"\n}'
EXTRA = b'{\n"classname" "trigger_script"\n"targetname" "lever"\n"function" "Lever"\n"origin" "0 0 0"\n}\n'


def main():
    game = os.path.join(sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "dist"), "cryoffear")
    camp = os.path.join(game, "custom", "scripttest")
    os.makedirs(os.path.join(camp, "maps"), exist_ok=True)
    os.makedirs(os.path.join(camp, "scripts"), exist_ok=True)
    for old, new in MAPS:
        data = bytearray(open(os.path.join(game, "maps", old.decode() + ".bsp"), "rb").read())
        ofs, size = struct.unpack_from("<ii", data, 4)  # the entities, the first lump: a new copy at the end
        text = bytes(data[ofs:ofs + size]).rstrip(b"\0")
        for a, b in MAPS:
            text = text.replace(b'"' + a + b'"', b'"' + b + b'"')
        if old == MAPS[0][0]:
            at = text.index(b'"model" "*7"')
            start, end = text.rindex(b"{", 0, at), text.index(b"}", at) + 1
            assert b'"inter_door"' in text[start:end]
            text = text[:start] + BUTTON + text[end:] + EXTRA
        while len(data) % 4:
            data.append(0)
        struct.pack_into("<ii", data, 4, len(data), len(text) + 1)
        data += text + b"\0"
        open(os.path.join(camp, "maps", new.decode() + ".bsp"), "wb").write(data)
    with open(os.path.join(camp, "maps", "scripttest.custom"), "w") as f:
        f.write('"firstmap" "c_rctest1"\n"description" "ReCoF script test"\n"author" "ReCoF"\n')
    shutil.copy(os.path.join(HERE, "scripts", "maps", "ok_demo.as"), os.path.join(camp, "scripts", "main.as"))
    print("made %s" % camp)


if __name__ == "__main__":
    main()
