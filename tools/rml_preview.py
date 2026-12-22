"""ReCoF (B600): builds tools/rml_preview and draws an RML page of the RmlUi trial into a PNG, without the game.

    python tools/rml_preview.py <page> <out.png> [--size 1920x1080] [--hover x y] [--click x y]...

The page is a path in the game's files (resource/rml/demo.rml), read from tools/dist_extra/cryoffear, then
dist/cryoffear and dist/valve (--roots replaces the list). It links the RmlUi,
FreeType and rc_rml_render objects the last `build.py link client` compiled (build/link_obj/client)."""
import argparse
import glob
import os
import struct
import subprocess
import sys
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import msvc1444  # noqa: E402

OUT_DIR = os.path.join(ROOT, "build", "rml_preview")
EXE = os.path.join(OUT_DIR, "rml_preview.exe")


def build():
    objdir = os.path.join(ROOT, "build", "link_obj", "client")
    objs = sorted(glob.glob(os.path.join(objdir, "external", "rmlui", "**", "*.obj"), recursive=True))
    objs += sorted(glob.glob(os.path.join(objdir, "external", "freetype", "**", "*.obj"), recursive=True))
    objs.append(os.path.join(objdir, "cl_dll", "rc_rml_render.obj"))
    if len(objs) < 200 or not all(os.path.exists(o) for o in objs):
        sys.exit("link client.dll first (python tools/build.py link client)")
    os.makedirs(OUT_DIR, exist_ok=True)
    # B615: the game's DevIL beside the exe, for PNG and JPG pictures (rc_rml_render.cpp RcRml_DecodeDevIL)
    devil = os.path.join(ROOT, "dist", "devil.dll")
    if os.path.exists(devil):
        import shutil
        shutil.copy(devil, os.path.join(OUT_DIR, "DevIL.dll"))
    obj = os.path.join(OUT_DIR, "rml_preview.obj")
    cl = [msvc1444.cl_path(), "/nologo", "/c", "/O2", "/EHsc", "/MT", "/std:c++17", "/Zc:inline", "/DRMLUI_STATIC_LIB",
          "/DWIN32", "/DNDEBUG", "/I" + os.path.join(ROOT, "src", "external", "RmlUi", "Include"),
          "/Fo" + obj, os.path.join(ROOT, "tools", "rml_preview", "rml_preview.cpp")]
    link = [msvc1444.link_path(), "/nologo", "/subsystem:console", "/machine:X86", "/out:" + EXE, obj] + objs + \
        ["opengl32.lib", "user32.lib", "gdi32.lib", "kernel32.lib"]
    for cmd in (cl, link):
        res = subprocess.run(cmd, env=msvc1444.env(), cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        if res.returncode:
            print(res.stdout.decode("latin-1")[-4000:])
            sys.exit("rml_preview did not build")


def tga_to_png(tga, png):
    d = open(tga, "rb").read()
    w, h = struct.unpack("<HH", d[12:16])
    px = d[18:]
    rows = []
    for y in range(h - 1, -1, -1):  # the TGA's rows are bottom first
        row = px[y * w * 4:(y + 1) * w * 4]
        out = bytearray(w * 3)
        out[0::3] = row[2::4]
        out[1::3] = row[1::4]
        out[2::3] = row[0::4]
        rows.append(b"\0" + bytes(out))

    def chunk(kind, data):
        c = kind + data
        return struct.pack(">I", len(data)) + c + struct.pack(">I", zlib.crc32(c) & 0xFFFFFFFF)
    open(png, "wb").write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) +
                          chunk(b"IDAT", zlib.compress(b"".join(rows), 6)) + chunk(b"IEND", b""))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("page")
    ap.add_argument("out")
    ap.add_argument("--size", default="1920x1080")
    ap.add_argument("--hover", nargs=2, action="append", default=[])
    ap.add_argument("--click", nargs=2, action="append", default=[])
    ap.add_argument("--roots", default=";".join(os.path.join(ROOT, *p) for p in (
        ("tools", "dist_extra", "cryoffear"), ("dist", "cryoffear"), ("dist", "valve"))))
    a = ap.parse_args()
    build()
    w, h = a.size.split("x")
    tga = os.path.splitext(a.out)[0] + ".tga"
    cmd = [EXE, a.roots, a.page, tga, w, h]
    for x, y in a.hover:
        cmd += ["hover", x, y]
    for x, y in a.click:
        cmd += ["click", x, y]
    res = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=60)
    sys.stdout.write(res.stdout.decode("latin-1"))
    if res.returncode:
        sys.exit("rml_preview failed")
    tga_to_png(tga, a.out)
    os.remove(tga)
    print("wrote", a.out)


if __name__ == "__main__":
    main()
