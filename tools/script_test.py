"""Tests the campaign scripts of the built hl.dll (B593) without the game.

Usage:
  python tools/script_test.py [--bin build/bin] [--map <name>] [--verbose]
  python tools/script_test.py --api       writes docs/script-api.md and docs/as.predefined

tools/script_test/script_test.cpp is an engine of stand-ins that loads hl.dll and starts each script of
tools/script_test/scripts/maps as a map; the scripts say what has to be in the console ("// expect: ..."). Everything
happens in build/script_test. The game is never started, and Steam is not asked for (the stand-in is a dedicated
server).
"""
import argparse
import os
import re
import shutil
import struct
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import msvc1444 as vc  # noqa: E402

HERE = os.path.join(ROOT, "tools", "script_test")
OUT = os.path.join(ROOT, "build", "script_test")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--bin", default=os.path.join(ROOT, "build", "bin"))
    ap.add_argument("--map")
    ap.add_argument("--verbose", action="store_true")
    ap.add_argument("--api", action="store_true")
    args = ap.parse_args()
    game = os.path.join(OUT, "cryoffear")
    camp = os.path.join(game, "custom", "test")
    if os.path.isdir(game):
        shutil.rmtree(game)
    shutil.copytree(os.path.join(HERE, "scripts"), os.path.join(camp, "scripts"))
    for rel in ["sound/doors/test.wav", "sound/doors/doorstop1.wav", "models/test.mdl"]:
        p = os.path.join(camp, *rel.split("/"))
        os.makedirs(os.path.dirname(p), exist_ok=True)
        open(p, "wb").write(b"test")
    # the examples of docs/scripting.md have to compile
    guide = open(os.path.join(ROOT, "docs", "scripting.md"), encoding="utf-8").read()
    for i, block in enumerate(re.findall(r"```cpp\n(.*?)```", guide, re.S)):
        with open(os.path.join(camp, "scripts", "maps", "guide_%d.as" % (i + 1)), "w") as f:
            f.write(block + "// expect: guide_%d.as runs\n" % (i + 1))
    # the template campaign's keypad (B606): its lever opens the keypad, the player types the code
    tpl = open(os.path.join(ROOT, "sdk", "template", "rctemplate", "scripts", "maps", "rctemplate2.as"), encoding="latin-1").read()
    tpl += "\nvoid Lever(Player@ who) { OpenKeypad(who); }\n" + "".join("// %s\n" % l for l in [
        "expect: [sent] hint.rml", "expect: [sent] keypad.rml", "expect: [sent] 1---", "expect: [sent] 1987",
        "never: ERRORS", "client: rc_page digit 1", "client: rc_page digit 9", "client: rc_page digit 8",
        "client: rc_page digit 7", "client: rc_page enter"])
    open(os.path.join(camp, "scripts", "maps", "tpl_keypad.as"), "w", encoding="latin-1").write(tpl)
    os.makedirs(os.path.join(camp, "maps"))
    for n in os.listdir(os.path.join(camp, "scripts", "maps")):
        open(os.path.join(camp, "maps", n[:-3] + ".bsp"), "wb").close()

    # rc_campaign_check (B602): a map with an entity lump, a manifest, a game file the campaign replaces, a file
    # another campaign ships too
    ents = ('{ "classname" "worldspawn" "wad" "\\half-life\\cryoffear\\nothere.wad" "skyname" "nosky" }\n'
            '{ "classname" "ambient_generic" "message" "ambience/missing.wav" }\n'
            '{ "classname" "env_sprite" "model" "sprites/missing.spr" }\n'
            '{ "classname" "monster_furniture" "model" "models/test.mdl" }\n'
            '{ "classname" "trigger_changelevel" "map" "c_nowhere" }\n').encode() + b"\0"
    lumps = [(4 + 15 * 8, len(ents))] + [(0, 0)] * 14
    open(os.path.join(camp, "maps", "check1.bsp"), "wb").write(
        struct.pack("<i", 30) + b"".join(struct.pack("<ii", o, n) for o, n in lumps) + ents)
    open(os.path.join(camp, "maps", "test.custom"), "w").write('"firstmap" "check1"\n"description" "Test"\n"author" "me"\n')
    for rel in ["models/test.mdl", "custom/other/sound/doors/test.wav"]:
        p = os.path.join(game, *rel.split("/"))
        os.makedirs(os.path.dirname(p), exist_ok=True)
        open(p, "wb").write(b"game")
    vc.check()
    exe = os.path.join(OUT, "script_test.exe")
    inc = ["/I" + os.path.join(ROOT, "src", d) for d in ("dlls", "engine", "common", "pm_shared", "game_shared")]
    cmd = [vc.cl_path(), "/nologo", "/EHsc", "/MT", "/W1", "/Od", "/DWIN32", "/D_WINDOWS", "/D_CRT_SECURE_NO_WARNINGS", "/DQUIVER", "/DVOXEL",
           "/DQUAKE2", "/DVALVE_DLL"] + inc + [os.path.join(HERE, "script_test.cpp"), "/Fo" + OUT + os.sep, "/Fe" + exe]
    r = subprocess.run(cmd, env=vc.env(), cwd=OUT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace")
    if r.returncode:
        sys.exit(r.stdout)
    shutil.copy(os.path.join(args.bin, "hl.dll"), OUT)
    shutil.copy(os.path.join(ROOT, "versions", "1.6a", "steam_api.dll"), OUT)
    env = dict(os.environ)
    if args.verbose:
        env["VERBOSE"] = "1"
    cmd = [exe, os.path.join(OUT, "hl.dll")]
    if args.api:
        cmd.append("api")
    elif args.map:
        cmd.append(args.map)
    try:
        rc = subprocess.run(cmd, cwd=OUT, env=env, timeout=600).returncode
    except subprocess.TimeoutExpired:
        sys.exit("FAILED: no end after 600 s")
    if rc == 0 and args.api:
        shutil.copy(os.path.join(game, "script-api.md"), os.path.join(ROOT, "docs", "script-api.md"))
        shutil.copy(os.path.join(game, "as.predefined"), os.path.join(ROOT, "docs"))
    if rc:
        print("exit code %#x" % (rc & 0xFFFFFFFF))
    sys.exit(1 if rc else 0)


if __name__ == "__main__":
    main()
