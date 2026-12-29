"""Reproducible, isolated regression sessions for Gloamdelve 2.0 on Windows.

    python -B Tools/vigil_session.py --tag First controller study guard quality
    python -B Tools/vigil_session.py --tag Cooked --exe Saved/VigilStage_Dev01/Windows materials map studyAll
    python -B Tools/vigil_session.py --tag Cooked --verify materials map studyAll

Each case creates a new save root beneath Saved/QA_<tag><case>. Try a new tag for a new run.
Only Development games understand the test driver. Use check_release.py on Shipping builds.
No input is sent to the OS. Gamepad events are delivered directly to Unreal's viewport.
"""
import argparse
from dataclasses import dataclass
from pathlib import Path
import os
import re
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
SAVED = ROOT / "Saved"


@dataclass(frozen=True)
class Case:
    script: str
    floor: int
    verifier: str
    extra: str = ""
    quality: str = "high"
    seed: int = 1234
    audio: bool = False
    limit: int = 650


TRACE = "-GloamTracePreview"
GRIP = TRACE + " -GloamTraceFitting"
VERIFY = "--verify --log {log} --shots {shots}"
CASES = {
    "discoveries": Case("vigil_discoveries", 4, "vigil_discoveries.py {name}", "-GloamTraceElements -GloamTraceCasts",quality="small"),
    "palette": Case("vigil_palette", 4, "vigil_palette.py {name}", "-GloamTraceElements -GloamTraceCasts",quality="small"),
    "pin": Case("vigil_pin", 4, "vigil_pin.py {name}", "-GloamTraceElements -GloamTraceCasts -GloamTraceCue",quality="small"),
    "pinLimit": Case("vigil_pin_limit", 4, "vigil_pin.py {name} limited", "-GloamTraceElements -GloamTraceCasts -GloamTraceCue",quality="small"),
    "elementHits": Case("vigil_element_hits", 4, "vigil_element_hits.py {name}", "-GloamTraceElements -GloamTraceCasts",quality="small"),
    "dailyMix": Case("vigil_daily_mix", 12, "vigil_discoveries.py {name} daily", "-GloamTraceElements -GloamTraceCasts",quality="small"),
    "jewels": Case("vigil_jewels", 4, "test_vigil_satchels.py {name}", quality="small"),
    "groups": Case("vigil_groups", 4, "vigil_groups.py {name}", quality="small"),
    "sites": Case("vigil_sites", 8, "vigil_sites.py {log}", "-GloamTraceRegions", quality="small", seed=-524638808),
    "inspect": Case("vigil_inspect", 4, "vigil_inspect.py {name}", quality="small"),
    "controller": Case("vigil_check", 0, "vigil_output.py {name} controller"),
    "names": Case("vigil_names", 0, "vigil_names.py {name}", "-GloamTraceNames", quality="small"),
    "sticks": Case("vigil_sticks", 0, "vigil_sticks.py {name}", TRACE,quality="small"),
    "raft": Case("vigil_raft",20,"vigil_raft.py {name}",quality="small"),
    "search": Case("vigil_search", 0, "vigil_search.py {name}", TRACE, quality="small"),
    "rally": Case("vigil_rally", 4, "vigil_expansion.py {name} rally", "-GloamFittingTest -GloamTraceCasts", limit=1000),
    "stars": Case("vigil_stars", 4, "vigil_expansion.py {name} stars", "-GloamFittingTest", limit=660),
    "attributes": Case("aurora_attributes", 6, "vigil_expansion.py {name} attributes", limit=900),
    "guard": Case("vigil_guard", 4, "vigil_output.py {name} guard", "-GloamTestPadGuard"),
    "quality": Case("v4_quality", 8, "vigil_output.py {name} quality"),
    "auto": Case("vigil_quality_probe", 5, "vigil_output.py {name} auto", quality="auto"),
    "laptop": Case("vigil_laptop", 8, "vigil_output.py {name} laptop", quality="small"),
    "constrained": Case("vigil_quality_probe",5,"vigil_quality_check.py {name}","-GloamTestConstrained",quality="small"),
    "seals": Case("vigil_seals", 8, "vigil_expansion.py {name} seals", limit=730),
    "reactions": Case("vigil_reactions", 4, "vigil_reactions.py {name}",quality="small"),
    "follow": Case("vigil_follow", 4, "vigil_follow.py {name}", "-GloamTraceCue -GloamTraceElements -GloamTraceCasts",quality="small"),
    "rescue": Case("vigil_rescue", 358, "vigil_rescue.py {name}", quality="small"),
    "finder": Case("vigil_finder", 4, "vigil_finder.py {name}", "-GloamFittingTest", quality="small"),
    "twins": Case("vigil_twins", 4, "vigil_twins.py {name}", quality="small"),
    # Unreal suppresses .ini writes with -Multiprocess. The packaged game has
    # an isolated UserDir here, so allow this one case to persist its local cap.
    "framerate": Case("vigil_cap", 0, "vigil_framecap.py {name}", "-MultiprocessSaveConfig",quality="small"),
    "matches": Case("vigil_matches", 4, "vigil_weapons.py --brief --log {name}", "-GloamTraceCasts -GloamTraceWeapons", limit=1200),
    "study": Case("vigil_study", 0, "vigil_study.py " + VERIFY, TRACE),
    "studyAll": Case("vigil_study_all", 0, "vigil_study.py --full " + VERIFY, TRACE, limit=1800),
    "stage": Case("aurora_stage_full", 0, "aurora_stage.py --require-motion --require-framing --full " + VERIFY, TRACE, limit=1950),
    "portraits": Case("aurora_preview_full", 0, "aurora_preview.py --require-eviction --full " + VERIFY, TRACE, limit=1850),
    "gear": Case("vigil_harbour", 4, "vigil_fitting.py {name}", TRACE + " -GloamFittingTest"),
    "companions": Case("aurora_companions", 22, "aurora_companions.py --require-grips " + VERIFY, GRIP),
    "offhands": Case("aurora_offhands", 0, "aurora_offhands.py " + VERIFY, GRIP),
    "offhandsAll": Case("aurora_offhands_full", 0, "aurora_offhands.py --full " + VERIFY, GRIP),
    "crossgrip": Case("aurora_crossgrip", 0, "aurora_crossgrip.py " + VERIFY, GRIP),
    "calling": Case("aurora_callings", 6, "aurora_callings.py " + VERIFY),
    "map": Case("atlas_pad", 1, "atlas_review.py --pad {log}"),
    "music": Case("atlas_music", 8, "atlas_review.py --music {log}", "-NonRealtimeAudio -UseFixedTimeStep -FPS=30", audio=True, limit=1000),
    "materials": Case("atlas_materials", 12, "atlas_review.py --materials {log} --material-shots {shots}"),
    "instruments": Case("atlas_instruments", 8, "atlas_review.py --stations {log}", "-NonRealtimeAudio -UseFixedTimeStep -FPS=30", seed=0, audio=True, limit=1100),
    "water": Case("v4_water", 12, "vigil_output.py {name} water", quality="ultra"),
    "waterSmall": Case("v4_water", 12, "vigil_output.py {name} water", quality="small"),
    "waterHigh": Case("v4_water", 12, "vigil_output.py {name} water"),
    "bounce": Case("aurora_nacre_wall", 5, "phase_lab.py --nacre {log} --shots {shots} --require-bounce"),
    "mother": Case("aurora_nacre", 5, "phase_lab.py --nacre {log} --shots {shots}"),
    "foes": Case("aurora_packs_all", 4, "pack_tours.py --group all --log {log} --shots {shots}", limit=1700),
    "encounters": Case("vigil_portraits", 4, "vigil_portraits.py --log {log} --shots {shots}", limit=1200),
    "closeups": Case("vigil_closeups", 4, "vigil_portraits.py --close --log {log} --shots {shots}", limit=1200),
    "surface": Case("vigil_surface", 4, "vigil_portraits.py --surface --log {log} --shots {shots}", limit=250),
    "examples": Case("vigil_examples", 4, "vigil_portraits.py --close --pilot --log {log} --shots {shots}", limit=450),
    "bosses1": Case("vigil_bosses", 4, "gate_tours.py --group original --log {log} --shots {shots}", limit=1800),
    "bosses2": Case("vigil_deep_bosses", 4, "gate_tours.py --group deep --log {log} --shots {shots}", limit=1800),
    "bosses3": Case("aurora_bosses_1_full", 4, "gate_tours.py --group 1 --full --log {log} --shots {shots}", limit=2400),
    "bosses4": Case("aurora_bosses_2_full", 4, "gate_tours.py --group 2 --full --log {log} --shots {shots}", limit=2400),
    "museum": Case("aurora_museum", 4, "gate_tours.py --group museum --log {log} --shots {shots}", limit=850),
    "rites": Case("atlas_vigils",8,"atlas_review.py --vigils {log} --prompt-shots {shots}","-GloamTraceRegions",seed=-524638808,limit=1100),
    "replay": Case("../../Saved/vigil_tides_replay",8,"atlas_review.py --arrivals {log} --shots {shots} --baseline Saved/VigilTidesOne.log","-GloamTraceRegions",seed=0,audio=True,limit=2000),
    "replay2": Case("../../Saved/vigil_tides_replay2",8,"atlas_review.py --arrivals {log} --shots {shots} --baseline Saved/VigilTidesTwo.log","-GloamTraceRegions",seed=0,audio=True,limit=2000),
    "regions1": Case("vigil_regions", 8, "atlas_review.py --arrivals {log} --shots {shots}", seed=0, audio=True, limit=1700),
    "regions2": Case("aurora_regions", 8, "atlas_review.py --arrivals {log} --shots {shots}", seed=0, audio=True, limit=1700),
}


def engine(exe):
    if exe:
        game = exe.resolve(strict=True)
        if game.is_dir():
            game = game / "Gloamdelve/Binaries/Win64/Gloamdelve.exe"
        if not game.is_file() or game.name != "Gloamdelve.exe" or game.parent.name != "Win64":
            raise ValueError("Pass the Development Windows directory or its Win64 game binary")
        return [str(game)]
    editor = Path.home() / "Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
    return [str(editor.resolve(strict=True)), str(ROOT / "Gloamdelve.uproject"), "/Game/Maps/L_Delve", "-game"]


def run(args, key):
    case, name = CASES[key], args.tag + key[0].upper() + key[1:]
    home, log = SAVED / ("QA_" + name), SAVED / (name + ".log")
    shots = home / "Saved/Tour"
    tour = ROOT / "Tools/tours" / (case.script + ".txt")
    if not args.verify:
        if key in ("replay", "replay2"):
            label = "VigilTidesOne" if key == "replay" else "VigilTidesTwo"
            subprocess.run([sys.executable,"-B",str(ROOT/"Tools"/"vigil_replay.py"),str(SAVED/(label+".log")),"--out",str(tour.resolve())],check=True,cwd=ROOT)
        if log.exists() or home.exists():
            raise FileExistsError(f"Choose a new --tag. {name} already has a QA session.")
        if not tour.is_file():
            raise FileNotFoundError(tour)
        if key == "framerate" and not args.exe:
            raise ValueError("A packaged Development --exe is needed for the isolated settings test")
        command = engine(args.exe)
        # Keep repeated 1080p tours bounded on workstations. Fixed-step
        # audio and explicit benchmarks can opt out of the wall-clock cap.
        command += ["-corelimit=6"]
        if args.cap:
            command.append(f"-ExecCmds=t.MaxFPS {args.cap}")
        home.mkdir(parents=True)
        command += ["-RenderOffscreen", "-windowed", "-ForceRes", "-ResX=1920", "-ResY=1080",
                    "-NoLiveCoding", "-Multiprocess", "-ModelContextProtocolPort=8036",
                    "-unattended", "-NoSplash", f"-UserDir={home}", f"-GloamTour={tour}",
                    f"-GloamSeed={case.seed}", f"-GloamQuality={case.quality}", f"-abslog={log}"]
        if not args.exe:
            # The per-run UserDir must isolate saves, but can read the editor's project metadata.
            # UE still validates packages normally and cannot write to the shared index.
            command += [f"-AssetRegistryCacheRootFolder={ROOT / 'Intermediate'}", "-NoAssetRegistryCacheWrite"]
        if case.floor:
            command.append(f"-GloamAuto={case.floor}")
        if not case.audio:
            command.append("-NoSound")
        if key not in ("guard", "controller") or not args.read_pad:
            command.append("-NoGamepad")
        command += case.extra.split()
        if args.adapter is not None:
            command += [f"-graphicsadapter={args.adapter}", "-noraytracing"]
            if case.quality=="high" and key not in ("waterHigh","quality"):
                command.remove("-GloamQuality=high")
                command.append("-GloamQuality=small")
        if args.fps and "-UseFixedTimeStep" not in command:
            command += ["-UseFixedTimeStep",f"-FPS={args.fps}"]
        if args.cap and "-UseFixedTimeStep" in command:
            command.append(f"-GloamTourCap={args.cap}")
        t = time.monotonic()
        print("Running", name, "using", tour.name, flush=True)
        subprocess.run(command, check=True, cwd=ROOT, env={**os.environ, "UE_SKIP_UBT_SDK_SETUP": "1"},
                       creationflags=subprocess.CREATE_NO_WINDOW, timeout=case.limit * (3 if args.adapter is not None else 1))
        print(f"{name} completed after {time.monotonic()-t:.1f}s", flush=True)
    data = log.read_text(encoding="utf8", errors="replace")
    bad = re.findall(r".*(?:Error: |Ensure condition failed|Assertion failed|Invalid material \[|Failed to find object).*", data)
    if bad or data.count("TOUR ends with 0") != 1:
        raise ValueError(f"Unsuccessful session {log}. {bad[:4]}")
    if key == "guard" and args.read_pad:
        connections = re.findall(r"GUARD enabled 1 attached (\d)", data)
        if len(connections) != 10 or "0" in connections:
            raise ValueError(f"Controller missing on one or more of ten checks {connections}")
        if not re.search(r"Input device connection change: NewState=EInputDeviceConnectionState::Connected, .*?Device Info=\S*(?:XInput|Gamepad|Controller)", data, re.I):
            raise ValueError("No platform controller registration in " + name)
    program, *template = case.verifier.split()
    flags = [word.format(log=str(log), shots=str(shots), name=name) for word in template]
    subprocess.run([sys.executable, "-B", str(ROOT / "Tools" / program), *flags], cwd=ROOT, check=True)
    if key in ("replay", "replay2"):
        label = "VigilTidesOne" if key == "replay" else "VigilTidesTwo"
        subprocess.run([sys.executable,"-B",str(ROOT/"Tools"/"vigil_replay.py"),str(SAVED/(label+".log")),"--check",str(log)],check=True,cwd=ROOT)
    print("PASS", name, log, flush=True)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    cli.add_argument("--tag", required=True, help="New label for this session")
    cli.add_argument("--cap", type=int, default=36, choices=range(0,241), metavar="FPS", help="Wall-clock frame cap for real-time tours, 0 for benchmarking")
    cli.add_argument("--adapter", type=int, choices=range(8), help="Check a second DirectX GPU with software tracing and Small settings")
    cli.add_argument("--fps", type=int, choices=(15,20,24,30,45,60,120), help="Use a reproducible simulation rate during a rendering test")
    cli.add_argument("--exe", type=Path, help="Development Windows folder or actual game executable")
    cli.add_argument("--verify", action="store_true", help="Only check existing results")
    cli.add_argument("--read-pad", action="store_true", help="Allow guard and controller to sample the computer's controller connection")
    cli.add_argument("cases", nargs="+", choices=CASES)
    opts = cli.parse_args()
    if not re.fullmatch(r"[A-Za-z][A-Za-z0-9_-]{0,34}", opts.tag):
        cli.error("Use a short tag with letters, numbers, underscores or hyphens")
    if len(opts.cases) != len(set(opts.cases)):
        cli.error("Duplicate test names. Each session must have its own folder.")
    for key in opts.cases:
        run(opts, key)
