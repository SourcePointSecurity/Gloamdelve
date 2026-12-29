"""Make and verify the local Windows handoff without modifying the playable folder.

    python -B Tools/release/portable.py
    python -B Tools/release/portable.py --verify

Use ZIP64 for the >4 GiB UCAS container. All large game and guide assets are
already compressed. Copy them without re-encoding and verify every entry before
exposing the finished archive. There is no dependency on an extraction program.
"""
from __future__ import annotations
import argparse
from hashlib import sha256
from pathlib import Path
import shutil
import zipfile

DIST = Path(__file__).resolve().parents[2] / "Dist"
GAME = DIST / "Gloamdelve 2.0"
ARCHIVE = DIST / "Gloamdelve-2.0-Windows-x64.zip"
BLOCK = 4 * 1024 * 1024


def digest(src, dst=None):
    hashed = sha256()
    while data := src.read(BLOCK):
        if dst is not None:
            dst.write(data)
        hashed.update(data)
    return hashed.hexdigest()


def inventory(game):
    result = {}
    for file in game.rglob("*"):
        if file.is_symlink() or getattr(file, "is_junction", lambda: False)() or not file.resolve().is_relative_to(game.resolve()):
            raise ValueError(f"Unexpected link in game folder {file}")
        if not file.is_file():
            continue
        name = file.relative_to(game.parent).as_posix()
        if any(s.lower() in {"saved", "savegames", "crashes", ".git"} for s in file.parts[len(game.parts):]) or file.suffix.lower() in {".sav",".pdb",".log",".tmp"}:
            raise ValueError(f"Unexpected player or developer file {name}")
        result[name] = file
    if not result:
        raise ValueError(f"No files in {game}")
    return dict(sorted(result.items()))


def contents(files):
    hashes = {}
    for name, path in files.items():
        with path.open("rb") as src:
            hashes[name] = digest(src)
    return hashes


def compatible(archive, expected):
    # ZipExtFile checks CRC on each entry. Compare against the source hashes as well.
    with zipfile.ZipFile(archive, "r") as z:
        if sorted(z.namelist()) != sorted(expected):
            raise ValueError("The list of files changed")
        for name, value in expected.items():
            with z.open(name) as f:
                if digest(f) != value:
                    raise ValueError(f"Entry differs from the source: {name}")
    print("Verified", len(expected), "files including every packed container", flush=True)


def checksum(file):
    with file.open("rb") as f:
        return digest(f)


def pack(files, archive):
    side = archive.with_suffix(".zip.sha256")
    partial = archive.with_suffix(".zip.partial")
    for f in (archive, side, partial):
        if f.exists():
            raise FileExistsError(f)
    total = sum(f.stat().st_size for f in files.values())
    if shutil.disk_usage(archive.parent).free < total + (10 << 30):
        raise OSError("Insufficient scratch space for a second copy of this build")
    print(f"Writing {len(files)} files, {total / 1e9:.2f} GB", flush=True)
    hashes = {}
    with zipfile.ZipFile(partial, "x", allowZip64=True) as z:
        for name, file in files.items():
            info = zipfile.ZipInfo.from_file(file, name)
            with file.open("rb") as src, z.open(info, "w") as dest:
                hashes[name] = digest(src, dest)
    compatible(partial, hashes)
    key = checksum(partial)
    if archive.exists():
        raise FileExistsError(archive)
    partial.rename(archive)
    with side.open("x", encoding="utf-8", newline="\n") as f:
        f.write(f"{key}  {archive.name}\n")
    print(key, archive.name, flush=True)
    return hashes


def verify(files, archive):
    expected = archive.with_suffix(".zip.sha256").read_text(encoding="utf-8").strip()
    if f"{checksum(archive)}  {archive.name}" != expected:
        raise ValueError("The archive checksum changed")
    compatible(archive, contents(files))
    print("Verified", archive.name, "against the playable folder and SHA-256 file")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--game",type=Path,default=GAME,help="The new Windows Shipping folder")
    p.add_argument("--verify", action="store_true")
    p.add_argument("--output-dir", type=Path, default=DIST, help="Place the additional ZIP on a drive with space")
    args = p.parse_args()
    game = args.game.resolve()
    for required in ("Gloamdelve.exe", "HOW TO PLAY.html", "LICENSES.txt", "FIELD_GUIDE.html",
                     "Gloamdelve/Binaries/Win64/Gloamdelve-Win64-Shipping.exe",
                     "Gloamdelve/Content/Paks/Gloamdelve-Windows.ucas"):
        if not (game / required).is_file():
            raise FileNotFoundError(required)
    files = inventory(game)
    root = args.output_dir.resolve()
    if root.is_relative_to(game):
        raise ValueError("Keep the zip outside the playable folder")
    archive = root / ARCHIVE.name
    if args.verify:
        verify(files, archive)
    else:
        root.mkdir(exist_ok=True)
        pack(files, archive)


if __name__ == "__main__":
    main()
