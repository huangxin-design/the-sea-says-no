"""Download and verify Dock 07 project files. Never starts a game or editor."""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import shutil
import urllib.request
import zipfile


INDEX = Path(__file__).resolve().parents[1] / "docs" / "catalog"
RELEASE = json.loads((INDEX / "downloads.json").read_text(encoding="utf-8"))
MEMBERS = json.loads((INDEX / "members.json").read_text(encoding="utf-8"))
BASE = "https://github.com/huangxin-design/the-sea-says-no/releases/download/v0.6.0-r6.1/"
GROUPS = {
    "windows": {"play"}, "film": {"film"}, "core": {"build"},
    "art": {"assets"}, "reviews": {"review"}, "studio": {"studio"},
    "project": {"build", "assets", "review", "verify"},
    "archive": {"archive"}, "all": {a["group"] for a in RELEASE["assets"]},
}


def verify(file, size, digest):
    if file.stat().st_size != size:
        raise ValueError(f"Size mismatch: {file}")
    with file.open("rb") as stream:
        if hashlib.file_digest(stream, "sha256").hexdigest() != digest:
            raise ValueError(f"SHA-256 mismatch: {file}")


def destination(folder, member):
    path = PurePosixPath(member)
    if not path.parts or path.is_absolute() or ".." in path.parts or any(c in member for c in ":\\\0"):
        raise ValueError(member)
    target = folder.joinpath(*path.parts)
    if not target.resolve().is_relative_to(folder.resolve()) or target.is_symlink():
        raise ValueError(member)
    return target


def fetch(entry, folder, check):
    name, size, digest = (entry[k] for k in ("name", "size", "sha256"))
    if not re.fullmatch(r"[A-Za-z0-9._-]+", name) or RELEASE["base"] != BASE:
        raise ValueError("Unexpected release or filename")
    target = destination(folder, name)
    if check or target.exists():
        verify(target, size, digest)
        return target
    tmp = destination(folder, name + ".part")
    start = tmp.stat().st_size if tmp.exists() else 0
    if start < size:
        request = urllib.request.Request(BASE + name, headers={"Range": f"bytes={start}-"})
        with urllib.request.urlopen(request, timeout=180) as response:
            partial = response.status == 206
            if partial and not response.headers.get("Content-Range", "").startswith(f"bytes {start}-"):
                raise ValueError(f"Unexpected byte range for {name}")
            with tmp.open("ab" if partial else "wb") as output:
                shutil.copyfileobj(response, output, length=1024 * 1024)
    verify(tmp, size, digest)
    if target.exists():
        raise FileExistsError(target)
    tmp.rename(target)
    return target


def restore(archive, folder):
    # Only indexed project assets. No installers, executable extraction or open-after-download step.
    items = MEMBERS.get(archive.name, [])
    if not items:
        return
    def copy(source, record):
        member, length, digest = record
        target = destination(folder, member)
        if target.exists():
            verify(target, length, digest)
            return
        target.parent.mkdir(parents=True, exist_ok=True)
        partial = destination(folder, member + ".dock07-part")
        with partial.open("wb") as output:
            shutil.copyfileobj(source, output, length=1024 * 1024)
        verify(partial, length, digest)
        if target.exists():
            raise FileExistsError(target)
        partial.rename(target)

    if archive.suffix == ".zip":
        with zipfile.ZipFile(archive) as z:
            if sorted(z.namelist()) != sorted(row[0] for row in items):
                raise ValueError(f"Unexpected members: {archive}")
            for row in items:
                with z.open(row[0]) as source:
                    copy(source, row)
    else:
        row, = items
        with archive.open("rb") as source:
            copy(source, row)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    choice = parser.add_mutually_exclusive_group()
    choice.add_argument("--set", choices=GROUPS, help="Set to download")
    choice.add_argument("--pack", choices=[r["name"] for r in RELEASE["assets"]], metavar="FILENAME")
    parser.add_argument("--dest", type=Path, default=Path("retrieved"))
    parser.add_argument("--check", action="store_true", help="Verify files already on disk. No network.")
    parser.add_argument("--extract", action="store_true", help="Restore indexed files only. Windows stays zipped.")
    args = parser.parse_args()
    if not args.set and not args.pack:
        for name, keys in GROUPS.items():
            total = sum(r["size"] for r in RELEASE["assets"] if r["group"] in keys)
            print(f"{name:10s} {total / 1e6:10.1f} MB")
        return
    folder = args.dest.resolve()
    selected = [r for r in RELEASE["assets"] if r["name"] == args.pack or r["group"] in GROUPS.get(args.set, ())]
    if not args.check:
        folder.mkdir(parents=True, exist_ok=True)
    for i, entry in enumerate(selected, 1):
        print(f"{i}/{len(selected)}  {entry['name']}", flush=True)
        archive = fetch(entry, folder, args.check)
        if args.extract:
            restore(archive, folder)
    print("Verified", len(selected), "file(s)")


if __name__ == "__main__":
    main()
