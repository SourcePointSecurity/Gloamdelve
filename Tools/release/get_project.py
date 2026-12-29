"""Fetch and install Gloamdelve 2.0 project assets. Requires Python 3.10+.

Run from the checkout with:
  python Tools/release/get_project.py --cache ../gloamdelve-cache
See --help for the authoring archives, offline mode and verification.
"""
from __future__ import annotations

import argparse
from contextlib import ExitStack
from dataclasses import dataclass
import hashlib
import os
from pathlib import Path
import re
import shutil
import stat
import subprocess
import sys
import tempfile
import zipfile

HERE = Path(__file__).absolute().parent
MANIFEST = HERE / "project-2.0.tsv"
MANIFEST_SHA256 = "51b79e5ad4defd288bf9857e8444975587a1c161f4cdedc665e1d9314a3d21d9"
RELEASE = "https://github.com/SourcePointSecurity/Gloamdelve/releases/download/v2.0/"
CHUNK = 1024 * 1024
REPARSE = getattr(stat, "FILE_ATTRIBUTE_REPARSE_POINT", 0x400)
PROTECTED = {".git", "binaries", "intermediate", "saved", "savegames", "deriveddatacache"}
RESERVED = re.compile(r"(?:con|prn|aux|nul|com[0-9]|lpt[0-9])", re.I)


class ProjectError(Exception):
    """A release validation or destination problem the user can correct."""


@dataclass(frozen=True)
class Part:
    name: str
    size: int
    digest: str
    root: str


def records(with_art: bool) -> list[Part]:
    # Git may check out text files with CRLF. Pin the canonical LF form.
    text = MANIFEST.read_text(encoding="ascii")
    if hashlib.sha256(text.encode("ascii")).hexdigest() != MANIFEST_SHA256:
        raise ProjectError(f"Unexpected manifest. Restore {MANIFEST.name} from the v2.0 checkout.")
    table = {}
    for line in text.splitlines():
        digest, length, name = line.split("\t")
        if not re.fullmatch(r"[a-f0-9]{64}", digest) or int(length) < 1 or name in table:
            raise ProjectError(f"Invalid manifest row for {name}")
        table[name] = (int(length), digest)
    selected = []
    for stem, root, count in (("art", "Content", 12), ("sources", "Art", 7)):
        for i in range(1, count + 1):
            name = f"Project-{stem}-2.0-{i:02d}.zip"
            if name not in table:
                raise ProjectError(f"Manifest is missing {name}")
            size, digest = table.pop(name)
            if root == "Content" or with_art:
                selected.append(Part(name, size, digest, root))
    if table:
        raise ProjectError("Unexpected archives in project manifest.")
    return selected


def inspect_path(path: Path, *, folder: bool = False) -> os.stat_result | None:
    """Inspect the path itself, including broken symlinks and Windows junctions."""
    try:
        info = path.lstat()
    except FileNotFoundError:
        return None
    if stat.S_ISLNK(info.st_mode) or getattr(info, "st_file_attributes", 0) & REPARSE:
        raise ProjectError(f"Refusing a link or reparse point: {path}")
    check = stat.S_ISDIR if folder else stat.S_ISREG
    if not check(info.st_mode):
        raise ProjectError(f"Unexpected file type: {path}")
    return info


def check_folder(path: Path, *, create: bool = False) -> None:
    for current in (*reversed(path.parents), path):
        if inspect_path(current, folder=True) is None:
            if not create:
                raise ProjectError(f"Missing directory: {current}")
            current.mkdir()


def checked_zip(path: Path, part: Part) -> os.stat_result:
    info = inspect_path(path)
    if not info or info.st_size != part.size:
        raise ProjectError(f"Wrong size for {path}. Move it aside and retry.")
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        if not os.path.samestat(info, os.fstat(stream.fileno())):
            raise ProjectError(f"Archive changed while opening {path}.")
        while block := stream.read(CHUNK):
            digest.update(block)
    if digest.hexdigest() != part.digest:
        raise ProjectError(f"SHA-256 mismatch for {path}. Move it aside and retry.")
    return info


def publish_new(staged: Path, path: Path) -> None:
    # Never call replace() or overwrite a file created during verification.
    if os.name == "nt":
        staged.rename(path)  # Windows rename fails if the destination exists.
    else:
        os.link(staged, path, follow_symlinks=False)
        staged.unlink()  # Drop only our own temporary name after publication.


def fetch(cache: Path, part: Part, offline: bool) -> tuple[Path, os.stat_result]:
    path = cache / part.name
    if inspect_path(path):
        return path, checked_zip(path, part)
    if offline:
        raise ProjectError(f"Missing offline archive: {path}")
    staged = cache / (part.name + ".partial")
    prior = inspect_path(staged)
    start = prior.st_size if prior else 0
    if prior and (prior.st_nlink != 1 or start > part.size):
        raise ProjectError(f"Unexpected partial file: {staged}. Move it aside and retry.")
    if start < part.size:
        curl = (str(Path(os.environ["SystemRoot"]) / "System32" / "curl.exe")
                if os.name == "nt" else shutil.which("curl"))
        if not curl:
            raise ProjectError("Install curl or supply the archives in the offline cache.")
        args = [curl, "-q", "--fail", "--location", "--proto", "=https", "--proto-redir", "=https",
                "--connect-timeout", "30", "--speed-limit", "1024", "--speed-time", "120",
                "--progress-bar", "--max-filesize", str(part.size - start)]
        if start:
            print(f"Resuming {part.name} at byte {start:,}", flush=True)
            args.extend(["--range", f"{start}-"])
        # Redirect the response body into a file opened for exclusive creation
        # or append. curl never chooses filenames or unpacks the response.
        with staged.open("ab" if prior else "xb") as stream:
            if prior and not os.path.samestat(prior, os.fstat(stream.fileno())):
                raise ProjectError(f"Partial file changed while opening {staged}.")
            status = subprocess.run(args + [RELEASE + part.name], stdout=stream).returncode
        if status or staged.stat().st_size < part.size:
            raise ProjectError(f"Download interrupted for {part.name}. Rerun with the same cache.")
    verified = checked_zip(staged, part)
    publish_new(staged, path)
    return path, verified


@dataclass(frozen=True)
class Member:
    archive: zipfile.ZipFile
    entry: zipfile.ZipInfo
    target: Path


def safe_member(entry: zipfile.ZipInfo, root: str) -> tuple[str, ...]:
    name = entry.filename
    parts = tuple(name.split("/"))
    kind = stat.S_IFMT(entry.external_attr >> 16)
    allowed = {".uasset"} if root == "Content" else {".fbx", ".png", ".json", ".txt"}
    if (entry.orig_filename != name or len(parts) < 2 or parts[0] != root
            or kind not in (0, stat.S_IFREG) or entry.external_attr & (REPARSE | 0x10)
            or entry.flag_bits & 1 or Path(name).suffix not in allowed):
        raise ProjectError(f"Unexpected archive entry: {name!r}")
    # Only the release's portable asset names are accepted. This also excludes
    # device names, drive letters, streams, control characters and traversal.
    for index, part in enumerate(parts):
        pattern = r"[a-zA-Z0-9_-]+" if index < len(parts) - 1 else r"[a-zA-Z0-9_-]+\.[a-z0-9]+"
        if (not re.fullmatch(pattern, part) or part.casefold() in PROTECTED
                or RESERVED.fullmatch(part.split(".")[0])):
            raise ProjectError(f"Unsafe archive path: {name!r}")
    return parts


def inventory(stack: ExitStack, selected: list[Part], project: Path, cache: Path,
              offline: bool) -> list[Member]:
    members = []
    seen = {}
    for n, part in enumerate(selected, 1):
        print(f"[{n}/{len(selected)}] Checking {part.name}", flush=True)
        path, verified = fetch(cache, part, offline)
        stream = stack.enter_context(path.open("rb"))
        if not os.path.samestat(verified, os.fstat(stream.fileno())):
            raise ProjectError(f"Archive changed after verification: {path}")
        archive = stack.enter_context(zipfile.ZipFile(stream))
        if not archive.infolist():
            raise ProjectError(f"Empty archive: {part.name}")
        for entry in archive.infolist():
            parts = safe_member(entry, part.root)
            for i in range(1, len(parts) + 1):
                name = "/".join(parts[:i])
                key = name.casefold()
                if key in seen and (i == len(parts) or name != seen[key]):
                    raise ProjectError(f"Duplicate or inconsistent archive path: {entry.filename}")
                seen[key] = name
            members.append(Member(archive, entry, project.joinpath(*parts)))
    return members


def identical(item: Member, size: int) -> bool:
    # Git can change endings in tracked JSON files when checking out on
    # another OS. Preserve the user's copy, even when the ZIP uses CRLF.
    text = item.target.suffix in {".json", ".txt"}
    if size != item.entry.file_size and not text:
        return False
    with item.archive.open(item.entry) as source, item.target.open("rb") as current:
        if text:
            expected = source.read().replace(b"\r\n", b"\n")
            return size <= 2 * len(expected) and current.read().replace(b"\r\n", b"\n") == expected
        while block := source.read(CHUNK):
            if current.read(len(block)) != block:
                return False
        return not current.read(1)


def pending_files(project: Path, members: list[Member]) -> list[Member]:
    """Do a read-only pass over every destination before installing any files."""
    names = {}
    pending = []
    for item in members:
        here = project
        for component in item.target.relative_to(project).parts:
            if here not in names:
                exists = inspect_path(here, folder=True)
                names[here] = {}
                for child in os.listdir(here) if exists else ():
                    key = child.casefold()
                    names[here][key] = child if key not in names[here] else ""
            actual = names[here].get(component.casefold())
            if actual is not None and actual != component:
                raise ProjectError(f"Existing name conflicts by case with: {here / component}")
            here = here / component
        info = inspect_path(item.target)
        if not info:
            pending.append(item)
        elif not identical(item, info.st_size):
            raise ProjectError(f"Local file differs: {item.target}. Preserve your edits and use a clean checkout.")
    return pending


def install(project: Path, pending: list[Member]) -> None:
    needed = sum(item.entry.file_size for item in pending)
    if needed > shutil.disk_usage(project).free:
        raise ProjectError(f"Not enough free space to add {needed:,} bytes to {project}.")
    for index, item in enumerate(pending, 1):
        path = item.target
        check_folder(path.parent, create=True)
        # zipfile checks each member's CRC before we publish the finished file.
        with item.archive.open(item.entry) as source:
            with tempfile.NamedTemporaryFile(dir=path.parent, prefix=".gd-", delete=False) as out:
                shutil.copyfileobj(source, out, CHUNK)
                if out.tell() != item.entry.file_size:
                    raise ProjectError(f"Unexpected length when extracting {path}")
        publish_new(Path(out.name), path)
        if index % 2000 == 0:
            print(f"Added {index:,} / {len(pending):,} assets", flush=True)


def absolute(path: Path) -> Path:
    # Normalize relative paths without resolving away links we must reject.
    return Path(os.path.abspath(path.expanduser()))


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Verify and install Gloamdelve 2.0 source assets.",
                                     epilog="Existing edits stop installation. Plain-text files may use LF or CRLF endings.")
    parser.add_argument("--cache", type=Path, required=True, help="Directory for the reusable ZIP files")
    parser.add_argument("--project", type=Path, default=HERE.parents[1],
                        help="Directory containing Gloamdelve.uproject (default: this checkout)")
    parser.add_argument("--with-art", action="store_true",
                        help="Include seven authoring archives as well as all twelve Unreal content ZIPs")
    parser.add_argument("--offline", action="store_true", help="Use existing ZIPs only, without curl")
    parser.add_argument("--verify-only", action="store_true",
                        help="Download missing ZIPs and check sizes, SHA-256 and member paths without extraction")
    args = parser.parse_args(argv)
    try:
        project = absolute(args.project)
        cache = absolute(args.cache)
        if any(part.casefold() in PROTECTED for part in cache.parts):
            raise ProjectError("Do not use save, build or version-control folders for the cache.")
        if cache.is_relative_to(project):
            relative = cache.relative_to(project).parts
            if not relative or relative[0].casefold() in {"art", "content"}:
                raise ProjectError("Choose a separate cache, such as ../gloamdelve-cache.")
        if not args.verify_only:
            check_folder(project)
            if not inspect_path(project / "Gloamdelve.uproject"):
                raise ProjectError(f"Missing Gloamdelve.uproject in {project}. Use --project PATH.")
        selected = records(args.with_art)
        check_folder(cache, create=not args.offline)
        with ExitStack() as stack:
            members = inventory(stack, selected, project, cache, args.offline)
            print(f"Verified {len(selected)} archives containing {len(members):,} files.", flush=True)
            if args.verify_only:
                return 0
            print("Comparing existing assets before installation...", flush=True)
            pending = pending_files(project, members)
            reused = len(members) - len(pending)
            install(project, pending)
            print(f"Added {len(pending):,} files. Kept {reused:,} identical files in {project}.")
        return 0
    except (ProjectError, OSError, ValueError, zipfile.BadZipFile) as exc:
        print(f"Setup stopped. {exc}", file=sys.stderr)
        return 1
    except KeyboardInterrupt:
        print("\nInterrupted. Run again with the same cache to resume.", file=sys.stderr)
        return 130


if __name__ == "__main__":
    sys.exit(main())
