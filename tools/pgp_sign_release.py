"""Signs a published GitHub release with the ReCoF release PGP key.

    python tools/pgp_sign_release.py --tag v0.2.6-beta.1 [--repo caixax/ReCoF] [--replace] [--dry-run]

Downloads every asset of the release, checks each against the SHA-256 GitHub reports for it, writes
SHA256SUMS (the sha256sum format: "<hash>  <name>"), signs it with a detached ASCII-armored signature
(SHA256SUMS.asc) and uploads both to the release. Works for every ReCoF repository (ReCoF,
ReCoF-Launcher, ReCoF-Server, ReCoF-Autosplitter), so CI never needs the key.

The key lives in its own GnuPG home in ReCoF-Launcher/keys/gnupg (ignored by git, like the other
release keys). Its public half is RELEASE-KEY.asc at the root of this repository and
https://recof.dev/recof-release-key.asc.

Players verify with:
    gpg --import recof-release-key.asc
    gpg --verify SHA256SUMS.asc SHA256SUMS
    sha256sum -c SHA256SUMS --ignore-missing
"""
import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FINGERPRINT = "AAA869520011402291AE6B1825313F843590FF2A"
OWN_FILES = ("SHA256SUMS", "SHA256SUMS.asc")


def find_gpg():
    for path in (shutil.which("gpg"), r"C:\Program Files\Git\usr\bin\gpg.exe"):
        if path and os.path.exists(path):
            return path
    sys.exit("gpg not found (Git for Windows ships one in usr\\bin)")


def gpg_path(path):
    """Git for Windows' gpg is an MSYS program: it reads I:\\x as a relative path, so give it /i/x."""
    path = os.path.abspath(path).replace("\\", "/")
    if len(path) > 1 and path[1] == ":":
        path = "/" + path[0].lower() + path[2:]
    return path


def run(cmd, **kw):
    return subprocess.run(cmd, check=True, **kw)


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--tag", required=True)
    ap.add_argument("--repo", default="caixax/ReCoF")
    ap.add_argument("--gnupghome", default=os.path.join(os.path.dirname(ROOT), "ReCoF-Launcher", "keys", "gnupg"))
    ap.add_argument("--replace", action="store_true", help="replace SHA256SUMS and SHA256SUMS.asc if the release has them")
    ap.add_argument("--dry-run", action="store_true", help="sign in a temporary folder, upload nothing")
    args = ap.parse_args()

    if not os.path.isdir(args.gnupghome):
        sys.exit("no GnuPG home at %s: the release key is only on the release machine" % args.gnupghome)
    gpg = [find_gpg(), "--homedir", gpg_path(args.gnupghome), "--batch"]

    info = json.loads(subprocess.run(["gh", "release", "view", args.tag, "-R", args.repo, "--json", "assets,isDraft"],
                                     check=True, capture_output=True, text=True).stdout)
    assets = [a for a in info["assets"] if a["name"] not in OWN_FILES]
    present = [a["name"] for a in info["assets"] if a["name"] in OWN_FILES]
    if present and not args.replace:
        sys.exit("%s %s already has %s; --replace signs it again" % (args.repo, args.tag, ", ".join(present)))
    if not assets:
        sys.exit("%s %s has no assets" % (args.repo, args.tag))

    work = tempfile.mkdtemp(prefix="recof-sign-")
    try:
        lines = []
        for a in sorted(assets, key=lambda a: a["name"]):
            run(["gh", "release", "download", args.tag, "-R", args.repo, "--dir", work, "--pattern", a["name"], "--clobber"],
                stdout=subprocess.DEVNULL)
            digest = sha256(os.path.join(work, a["name"]))
            reported = (a.get("digest") or "").replace("sha256:", "")
            if reported and reported != digest:
                sys.exit("%s: downloaded SHA-256 %s, GitHub reports %s" % (a["name"], digest, reported))
            lines.append("%s  %s\n" % (digest, a["name"]))
            print("%s  %s%s" % (digest, a["name"], "" if reported else "  (GitHub reports no digest)"))

        sums = os.path.join(work, "SHA256SUMS")
        with open(sums, "w", newline="\n") as f:
            f.writelines(lines)
        sig = sums + ".asc"
        run(gpg + ["--local-user", FINGERPRINT, "--armor", "--detach-sign", "--output", gpg_path(sig), gpg_path(sums)])
        run(gpg + ["--verify", gpg_path(sig), gpg_path(sums)], stderr=subprocess.DEVNULL)
        print("signed with %s" % FINGERPRINT)

        if args.dry_run:
            print("dry run: nothing uploaded; files in %s" % work)
            work = None
            return
        cmd = ["gh", "release", "upload", args.tag, "-R", args.repo, sums, sig]
        if present:
            cmd.append("--clobber")
        run(cmd)
        print("uploaded SHA256SUMS and SHA256SUMS.asc to %s %s" % (args.repo, args.tag))
    finally:
        if work:
            shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    main()
