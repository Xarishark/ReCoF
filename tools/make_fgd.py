"""ReCoF (B603): writes sdk/cryoffear.fgd, the entity definitions for Hammer, J.A.C.K. and TrenchBroom, from the
game's own source (src/dlls), so it lists what hl.dll really has and never drifts from it.

    python tools/make_fgd.py [--out sdk/cryoffear.fgd] [--check]

For each class name LINK_ENTITY_TO_CLASS gives (one class can have several names):
- the keys its KeyValue reads, and those of every class it is built on (KeyValue hands on what it does not know), with
  the type the code reads them as (atoi, atof, a string, a target name) and the comment on the line, if any
- the entity variables its own code uses (pev->health, pev->speed, pev->message ...), which any entity can be given
- the spawnflags: the SF_ names its code tests and their values, and plain numbers tested on pev->spawnflags
- brush (SolidClass) when its Spawn makes it a brush (SOLID_BSP, MOVETYPE_PUSH, InitTrigger), otherwise a point
- the model and the size its Spawn sets with literal values, for the editor's preview
--check exits 1 when the file in the repository is not what the source gives (for a commit hook or CI).
"""
import argparse
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "src", "dlls")

# the bases every entity of a kind is built on: their keys are inherited, but the entity variables their code uses
# are not given to every entity built on them (CBaseEntity's code touches nearly all of them)
CORE = {"CBaseEntity", "CPointEntity", "CBaseDelay", "CBaseAnimating", "CBaseToggle", "CBaseMonster",
        "CBasePlayerItem", "CBasePlayerWeapon", "CBasePlayerAmmo", "CItem", "CBaseSpreadWeapon", "CBaseToggleWeapon",
        "CSquadMonster", "CTalkMonster", "CBasePlayer"}

# entity variables (entvars_t) any entity can be given, with how the editor shows them
ENTVARS = {
    "health": ("Health", "a number"), "max_health": ("Max health", "a number"), "speed": ("Speed", "a number"),
    "dmg": ("Damage", "a number"), "message": ("Message", "text, a sound or a name, as the entity uses it"),
    "netname": ("Netname", "a name, as the entity uses it"), "noise": ("Noise", "a sound"),
    "noise1": ("Noise 1", "a sound"), "noise2": ("Noise 2", "a sound"), "noise3": ("Noise 3", "a sound"),
    "skin": ("Skin", "a number"), "body": ("Body", "a number"), "scale": ("Scale", "a number"),
    "frags": ("Frags", "a number, as the entity uses it"), "gravity": ("Gravity", "a fraction of normal gravity"),
    "friction": ("Friction", "a fraction"), "team": ("Team", "a number"), "impulse": ("Impulse", "a number"),
    "armorvalue": ("Armor value", "a number"), "sequence": ("Sequence", "an animation number"),
    "framerate": ("Frame rate", "a number"), "frame": ("Frame", "a number"), "model": ("Model", "a model or sprite"),
}

# the size macros of src/dlls/util.h (Cry of Fear's human hull is 12 wide, not Half-Life's 16)
HULLS = {"VEC_HULL_MIN": ["-16", "-16", "-36"], "VEC_HULL_MAX": ["16", "16", "36"],
         "VEC_HUMAN_HULL_MIN": ["-12", "-12", "0"], "VEC_HUMAN_HULL_MAX": ["12", "12", "72"],
         "VEC_DUCK_HULL_MIN": ["-16", "-16", "-18"], "VEC_DUCK_HULL_MAX": ["16", "16", "18"]}

# keys a class's code reads from an entity variable no KeyValue names, which a map must give (B622): class name, then
# (key, type, label, default, description)
EXTRA_KEYS = {
    "cof_credits": [("iuser1", "integer", "Scroll speed", "15",
                     "How slowly the credits roll: each step is the screen height over this over 20 pixels; the game's "
                     "maps use 15. Without it (0) ReCoF uses 15; the original game crashes")],
}

RENDERMODES = [(0, "Normal"), (1, "Color"), (2, "Texture"), (3, "Glow"), (4, "Solid"), (5, "Additive")]
RENDERFX = [(0, "Normal"), (1, "Slow Pulse"), (2, "Fast Pulse"), (3, "Slow Wide Pulse"), (4, "Fast Wide Pulse"),
            (9, "Slow Strobe"), (10, "Fast Strobe"), (11, "Faster Strobe"), (12, "Slow Flicker"), (13, "Fast Flicker"),
            (5, "Slow Fade Away"), (6, "Fast Fade Away"), (7, "Slow Become Solid"), (8, "Fast Become Solid"),
            (14, "Constant Glow"), (15, "Distort"), (16, "Hologram (Distort + fade)")]


def strip_comments(text):
    """Block comments out, line comments kept (they describe keys), strings kept."""
    return re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), text, flags=re.S)


def body_at(text, i):
    """The text between the brace at or after i and its partner."""
    j = text.find("{", i)
    if j < 0:
        return "", i
    depth = 0
    k = j
    n = len(text)
    while k < n:
        c = text[k]
        if c == '"':
            k += 1
            while k < n and text[k] != '"':
                k += 2 if text[k] == "\\" else 1
        elif c == "'":
            k += 1
            while k < n and text[k] != "'":
                k += 2 if text[k] == "\\" else 1
        elif c == "/" and text.startswith("//", k):
            e = text.find("\n", k)
            k = n if e < 0 else e
            continue
        elif c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                return text[j + 1:k], k
        k += 1
    return text[j + 1:], n


def load_sources():
    files = {}
    for name in sorted(os.listdir(SRC)):
        if name.lower().endswith((".cpp", ".h")):
            files[name] = strip_comments(open(os.path.join(SRC, name), encoding="latin-1").read())
    return files


def parse(files):
    links = []          # (classname, class, file)
    parent = {}         # class -> base class
    methods = {}        # class -> {method: [bodies]}
    defines = {}        # SF_ name -> value
    comments = {}       # class -> the comment above its declaration
    for name, text in files.items():
        for m in re.finditer(r"LINK_ENTITY_TO_CLASS\s*\(\s*(\w+)\s*,\s*(\w+)\s*\)", text):
            links.append((m.group(1), m.group(2), name))
        for m in re.finditer(r"\bclass\s+(\w+)\s*:\s*(?:public|protected|private)?\s*(\w+)", text):
            parent.setdefault(m.group(1), m.group(2))
            # the class body: methods written inside it count as its code, and a KeyValue there as its KeyValue
            body, _ = body_at(text, m.end())
            methods.setdefault(m.group(1), {}).setdefault("__class__", []).append(body)
            if "szKeyName" in body:
                methods[m.group(1)].setdefault("KeyValue", []).append(body)
            # the comment lines right above the class
            before = text[:m.start()].rstrip().split("\n")
            lines = []
            while before and before[-1].strip().startswith("//"):
                lines.insert(0, before.pop().strip().lstrip("/").strip())
            lines = [l for l in lines if l and not set(l) <= set("=-*")]
            if lines and m.group(1) not in comments:
                comments[m.group(1)] = " ".join(lines)
        for m in re.finditer(r"#define\s+(SF_\w+)\s+\(?\s*((?:0x[0-9A-Fa-f]+)|(?:\d+)|(?:1\s*<<\s*\d+))\s*\)?", text):
            v = m.group(2).replace(" ", "")
            val = (1 << int(v.split("<<")[1])) if "<<" in v else int(v, 0)
            defines.setdefault(m.group(1), val)
        for m in re.finditer(r"\b(\w+)\s*::\s*(~?\w+)\s*\(([^;{}]*)\)\s*(?:const\s*)?\{", text):
            cls, meth = m.group(1), m.group(2)
            body, _ = body_at(text, m.end() - 1)
            methods.setdefault(cls, {}).setdefault(meth, []).append(body)
    return links, parent, methods, defines, comments


def spawn_text(cls, parent, methods, meth, depth=0):
    """The class's own Spawn (or the nearest base's), with the base Spawn functions it calls by name."""
    if depth > 8:
        return ""
    for c in ancestors(cls, parent):
        if meth in methods.get(c, {}):
            text = "\n".join(methods[c][meth])
            for base in set(re.findall(r"\b(\w+)\s*::\s*%s\s*\(" % meth, text)):
                if base != c:
                    text += "\n" + spawn_text(base, parent, methods, meth, depth + 1)
            return text
    return ""


def ancestors(cls, parent):
    out = []
    seen = set()
    while cls and cls not in seen:
        seen.add(cls)
        out.append(cls)
        cls = parent.get(cls)
    return out


KEY_RE = re.compile(r"(?:FStrEq|!\s*strcmp|!\s*stricmp|!\s*_stricmp|!\s*strcasecmp)\s*\(\s*(?:(\w+)\s*->\s*szKeyName\s*,\s*\"([^\"]+)\"|\"([^\"]+)\"\s*,\s*(\w+)\s*->\s*szKeyName)\s*\)")


def keyvalue_keys(body):
    """[(key, type, comment, recof)] of a KeyValue body."""
    out = []
    ms = list(KEY_RE.finditer(body))
    for i, m in enumerate(ms):
        key = m.group(2) or m.group(3)
        end = ms[i + 1].start() if i + 1 < len(ms) else len(body)
        branch = body[m.end():end]
        line_end = body.find("\n", m.end())
        line = body[m.end():line_end if line_end >= 0 else len(body)]
        comment = ""
        cm = re.search(r"//\s*(.*)", line)
        if cm:
            comment = cm.group(1).strip()
        recof = "ReCoF" in branch[:400] or "ReCoF" in comment
        kl = key.lower()
        if "atof" in branch[:300]:
            kind = "a number with decimals"
        elif "atoi" in branch[:300]:
            kind = "a whole number"
        elif "StringToVector" in branch[:300]:
            kind = "three numbers"
        elif "ALLOC_STRING" in branch[:300] or "MAKE_STRING" in branch[:300] or "strcpy" in branch[:300]:
            kind = "text"
        else:
            kind = ""
        if kl in ("target", "killtarget", "master", "netname") or kl.endswith("target") or kl.startswith("target"):
            ftype = "target_destination"
        elif kl == "targetname":
            ftype = "target_source"
        elif ("sound" in kl or kl.startswith("noise") or kl.endswith("snd")) and kind == "text":
            ftype = "sound"
        else:
            ftype = "string"
        out.append((key, ftype, kind, comment, recof))
    return out


def humanize(sf, cls_words):
    words = sf[3:].split("_")
    # drop the entity's own word (SF_DOOR_START_OPEN -> Start open), keep at least one word
    while len(words) > 1 and words[0].lower() in cls_words:
        words.pop(0)
    text = " ".join(words).lower()
    return text[:1].upper() + text[1:]


def fgd_text(s):
    return s.replace('"', "'").replace("\n", " ").strip()


def build(files):
    links, parent, methods, defines, comments = parse(files)
    out = []
    out.append("// Cry of Fear and ReCoF entities, for Hammer, J.A.C.K. and TrenchBroom.")
    out.append("// Made by ReCoF's tools/make_fgd.py from the game's own source (src/dlls): do not edit, run it again.")
    out.append("// Each entity lists the keys its code reads; ReCoF marks keys and entities only ReCoF has.")
    out.append("// Keys are plain text in the editor: the description says when the game reads a number.")
    out.append("")
    for name, line in (
            ("Targetname", "targetname(target_source) : \"Name\" : \"\" : \"The name other entities target it by\""),
            ("Target", "target(target_destination) : \"Target\" : \"\" : \"The entity or entities it triggers\""),
            ("Global", "globalname(string) : \"Global entity name\" : \"\" : \"Keeps its state across level changes\""),
            ("Angles", "angles(string) : \"Pitch Yaw Roll (Y Z X)\" : \"0 0 0\"")):
        out += ["@BaseClass = %s" % name, "[", "\t" + line, "]", ""]
    out.append("@BaseClass = RenderFields")
    out.append("[")
    out.append("\trendermode(choices) : \"Render Mode\" : 0 =")
    out.append("\t[")
    for v, n in RENDERMODES:
        out.append("\t\t%d : \"%s\"" % (v, n))
    out.append("\t]")
    out.append("\trenderamt(string) : \"FX Amount (1 - 255)\" : \"\"")
    out.append("\trendercolor(color255) : \"FX Color (R G B)\" : \"0 0 0\"")
    out.append("\trenderfx(choices) : \"Render FX\" : 0 =")
    out.append("\t[")
    for v, n in RENDERFX:
        out.append("\t\t%d : \"%s\"" % (v, n))
    out.append("\t]")
    out.append("]")
    out.append("")

    seen = set()
    count = 0
    for classname, cls, srcfile in sorted(links, key=lambda x: x[0].lower()):
        if classname.lower() in seen:
            continue
        seen.add(classname.lower())
        chain = ancestors(cls, parent)
        own = [c for c in chain if c not in CORE]
        # keys from every KeyValue in the chain, the class's own first
        keys = []
        known = set()
        for c in chain:
            for body in methods.get(c, {}).get("KeyValue", []):
                for k in keyvalue_keys(body):
                    if k[0].lower() not in known:
                        known.add(k[0].lower())
                        keys.append(k + (c,))
        code = "\n".join(b for c in own for bodies in methods.get(c, {}).values() for b in bodies)
        spawn = spawn_text(cls, parent, methods, "Spawn")
        precache = spawn_text(cls, parent, methods, "Precache")
        solid = bool(re.search(r"SOLID_BSP|MOVETYPE_PUSH\b|InitTrigger\s*\(", spawn)) or \
            ("SOLID_TRIGGER" in spawn and re.search(r"SET_MODEL\s*\([^;]*STRING\s*\(\s*pev\s*->\s*model", spawn)
             and not re.search(r"SET_MODEL\s*\([^;]*\"", spawn))
        if not spawn and (classname.startswith("func_") or classname.startswith("trigger_")):
            solid = True
        # entity variables its own code uses
        used = []
        for v in ENTVARS:
            if v in known or v in ("model",):
                continue
            if re.search(r"pev\s*->\s*%s\b" % v, code):
                used.append(v)
        uses_target = bool(re.search(r"pev\s*->\s*target\b|SUB_UseTargets|FireTargets", code + spawn))
        visible = solid or bool(re.search(r"SET_MODEL\s*\(", code + spawn + precache))
        # spawnflags
        flags = {}
        cls_words = set(w.lower() for w in re.findall(r"[A-Z][a-z]+|[a-z]+", cls[1:])) | \
            set(w.lower() for w in classname.split("_"))
        for c in own + [c for c in chain if c in CORE and c not in ("CBaseEntity",)]:
            for bodies in methods.get(c, {}).values():
                for b in bodies:
                    for sf in re.findall(r"\b(SF_\w+)\b", b):
                        if sf in defines and 0 < defines[sf] < (1 << 24):
                            flags.setdefault(defines[sf], (humanize(sf, cls_words), sf))
                    if c in own:
                        for n in re.findall(r"spawnflags\s*&\s*\(?\s*(\d+|0x[0-9A-Fa-f]+)\s*\)?", b):
                            val = int(n, 0)
                            if val and val & (val - 1) == 0 and val < (1 << 24):
                                flags.setdefault(val, ("Flag %d" % val, ""))
        # the editor's preview
        model = re.search(r"SET_MODEL\s*\(\s*(?:ENT\s*\(\s*pev\s*\)|edict\s*\(\s*\)|pev\s*->\s*pContainingEntity)\s*,\s*\"(models/[^\"]+\.mdl)\"", spawn + precache)
        size = re.search(r"UTIL_SetSize\s*\(\s*pev\s*,\s*Vector\s*\(([^)]*)\)\s*,\s*Vector\s*\(([^)]*)\)\s*\)", spawn)
        hull = re.search(r"UTIL_SetSize\s*\(\s*pev\s*,\s*(VEC_\w+)\s*,\s*(VEC_\w+)\s*\)", spawn)
        bases = ["Targetname"]
        if uses_target:
            bases.append("Target")
        bases.append("Global")
        if not solid:
            bases.append("Angles")
        if visible:
            bases.append("RenderFields")
        head = "@%s base(%s)" % ("SolidClass" if solid else "PointClass", ", ".join(bases))
        if not solid:
            if model:
                head += " studio(\"%s\")" % model.group(1)
            nums = []
            if size:
                nums = [re.sub(r"[^\d.\-]", "", x) for x in size.group(1).split(",") + size.group(2).split(",")]
                nums = [x for x in nums if re.fullmatch(r"-?\d+(\.\d+)?", x)]
            elif hull and hull.group(1) in HULLS and hull.group(2) in HULLS:
                nums = HULLS[hull.group(1)] + HULLS[hull.group(2)]
            if len(nums) == 6:
                head += " size(%s %s %s, %s %s %s)" % tuple(nums)
            if not model:
                head += " color(%s)" % ("255 0 0" if classname.startswith("monster_") else "220 220 220")
        desc = "%s (%s, %s)" % (classname, cls, srcfile)
        recof_entity = srcfile.startswith("rc_")
        if recof_entity:
            desc = "[ReCoF] " + desc
        out.append("%s = %s : \"%s\"" % (head, classname, fgd_text(desc)))
        out.append("[")
        for key, ftype, kind, comment, recof, where in keys:
            if key.lower() in ("targetname", "target", "globalname", "angles", "rendermode", "renderamt",
                               "rendercolor", "renderfx", "origin", "classname", "spawnflags"):
                continue
            text = "Read by %s::KeyValue" % where
            if kind:
                text += " as %s" % kind
            if comment:
                text += ": " + comment
            if recof:
                text = "[ReCoF] " + text
            out.append("\t%s(%s) : \"%s\" : \"\" : \"%s\"" % (key, ftype, key, fgd_text(text)))
        for key, ftype, label, default, text in EXTRA_KEYS.get(classname, []):
            out.append("\t%s(%s) : \"%s\" : %s : \"[ReCoF] %s\"" % (key, ftype, label, default, fgd_text(text)))
        for v in used:
            label, what = ENTVARS[v]
            ftype = "sound" if v.startswith("noise") else "string"
            out.append("\t%s(%s) : \"%s\" : \"\" : \"An entity variable its code uses (pev->%s): %s\"" % (v, ftype, label, v, what))
        if flags:
            out.append("\tspawnflags(flags) =")
            out.append("\t[")
            for val in sorted(flags):
                label, sf = flags[val]
                out.append("\t\t%d : \"%s\" : 0" % (val, fgd_text(label)))	# 3 fields: GoldSrc editors know no more
            out.append("\t]")
        out.append("]")
        out.append("")
        count += 1
    return "\n".join(out) + "\n", count


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(ROOT, "sdk", "cryoffear.fgd"))
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    text, count = build(load_sources())
    data = text.replace("\n", "\r\n").encode("latin-1", "replace")
    if a.check:
        same = os.path.exists(a.out) and open(a.out, "rb").read() == data
        print("%s is %s" % (a.out, "up to date" if same else "out of date: run tools/make_fgd.py"))
        sys.exit(0 if same else 1)
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    open(a.out, "wb").write(data)
    print("wrote %s: %d entities" % (a.out, count))


if __name__ == "__main__":
    main()
