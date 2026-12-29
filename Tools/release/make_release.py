"""Makes the folder that players get out of what Unreal packaged. Called by Tools/vigil_package.ps1 -Config Shipping.

  python Tools/release/make_release.py <packaged Windows folder> <release folder>

Moves the files (nothing is copied twice), leaves out what only developers need, and installs the offline guides beside the game.
Use a fresh destination so an earlier release and its saves are always preserved.
"""
import fnmatch, shutil, subprocess, sys
from pathlib import Path

from exe_properties import stamp

HERE = Path(__file__).resolve().parent
# Tools for looking into the graphics card, debug layers, lists of the packager, setup for another kind of processor, things a test start left.
UNWANTED = ["Manifest_*.txt", "*.pdb", "*.map", "*.exp", "*.lib", "*/VkLayer_*", "*/d3d12SDKLayers.dll", "*/vc_redist.arm64.exe", "*/CrashReportClient*",
            "*/Saved/*", "*.log", "*/DebugView*", "*.debug"]      # NOTICES.txt stays: Unreal puts it there because the makers of its parts must be named


def unwanted(root):
    for p in sorted(root.rglob("*")):
        if p.is_file():
            rel = p.relative_to(root).as_posix()
            if any(fnmatch.fnmatch("/" + rel, "/" + u if not u.startswith("*") else u) for u in UNWANTED): yield p


def main():
    if len(sys.argv) != 3: sys.exit(__doc__)
    made, to = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
    if not (made / "Gloamdelve.exe").exists(): sys.exit(f"no game in {made}")
    real = made / "Gloamdelve/Binaries/Win64/Gloamdelve-Win64-Shipping.exe"
    if not real.exists(): sys.exit(f"{real} is not there: this was not packaged as Shipping")
    if to.exists(): sys.exit(f"{to} exists. Choose a fresh release directory.")
    gone = 0
    for p in list(unwanted(made)):
        gone += p.stat().st_size; p.unlink(); print("left out:", p.relative_to(made).as_posix())
    for p in sorted((q for q in made.rglob("*") if q.is_dir()), key=lambda q: -len(q.parts)):
        if not any(p.iterdir()): p.rmdir()
    subprocess.run([sys.executable, str(HERE / "make_pages.py"), str(made)], check=True)
    subprocess.run([sys.executable, str(HERE / "bestiary.py"), str(made), "--weapon-match"], check=True)
    subprocess.run([sys.executable, str(HERE / "field_guide.py"), str(made), "--jobs", "2"], check=True)
    subprocess.run([sys.executable, str(HERE / "atlas.py"), str(made)], check=True)
    subprocess.run([sys.executable, str(HERE / "encounters.py"), "--target", str(made)], check=True)
    subprocess.run([sys.executable, str(HERE / "whats_new.py"), str(made)], check=True)
    stamp(made / "Gloamdelve.exe")
    to.parent.mkdir(parents=True, exist_ok=True)
    shutil.move(str(made), str(to))
    size = sum(p.stat().st_size for p in to.rglob("*") if p.is_file())
    print(f"release: {to}, {size / 1e9:.2f} GB, {gone / 1e6:.0f} MB left out")


if __name__ == "__main__": main()
