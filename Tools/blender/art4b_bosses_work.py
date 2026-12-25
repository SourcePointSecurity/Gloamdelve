"""Works through a list of boss pieces and pictures until its time is nearly over, so that one place at the gate is used well.
python Tools\\blender_gate.py --limit 900 -- --python Tools\\blender\\art4b_bosses_work.py -- <folder> [seconds]
<folder>/todo holds one empty file for each task, taken in the order of their names:
  10_make_SM_Mayor_Torso_whole     draws, bakes and exports one piece in one state (whole or hurt)
  10_try_SM_Dream_Hood_whole       the same without contact shadow, only for a look, nothing exported
  50_shot_mayor_game               one picture of the assembled boss (mayor, dream) or of a group (arena: mayor, dream, token)
Several of these can run side by side: a task is claimed by moving its file to <folder>/doing, afterwards to <folder>/done.
"""
import os
import sys
import time
import traceback

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import art4b_bosses_arena as aa  # noqa: E402
import art4b_bosses_core as bc  # noqa: E402
import art4b_dream as ad  # noqa: E402
import art4b_mayor as am  # noqa: E402

argv = sys.argv[sys.argv.index("--") + 1:]
folder, limit = argv[0], float(argv[1]) if len(argv) > 1 else 760.0
began = time.time()
for sub in ("todo", "doing", "done", "bad"):
    os.makedirs(os.path.join(folder, sub), exist_ok=True)


def claim():
    for name in sorted(os.listdir(os.path.join(folder, "todo"))):
        try:
            os.rename(os.path.join(folder, "todo", name), os.path.join(folder, "doing", name))
            return name
        except OSError:
            continue
    return None


while time.time() - began < limit:
    task = claim()
    if not task:
        print("NOTHING LEFT")
        break
    kind, rest = task.split("_", 2)[1:]
    t0, good = time.time(), True
    try:
        if kind in ("make", "try"):
            name, state = rest.rsplit("_", 1)
            script = am if "SM_Mayor_" in name else ad if "SM_Dream_" in name else aa
            sys.argv = ["work", "--", "--only", name[3:], "--state", state] + (["--export"] if kind == "make" else ["--quick"])
            bc.run(script.SPECS)
            made = name + ("_Hurt" if state == "hurt" else "")
            made = os.path.join(bc.OUT, made + ".fbx") if kind == "make" else os.path.join(bc.CACHE, made + "_HD.blend")
            good = os.path.exists(made) and os.path.getmtime(made) > t0 - 2
        else:
            group, shot = rest.split("_", 1)
            script = {"mayor": am, "dream": ad, "arena": aa}[group]
            sys.argv = ["work", "--", "--shots", shot, "--samples", "40"]
            script.main()
    except Exception:
        traceback.print_exc()
        good = False
    os.replace(os.path.join(folder, "doing", task), os.path.join(folder, "done" if good else "bad", task))
    print("TASK %s %s %.0f s" % (task, "done" if good else "BAD", time.time() - t0), flush=True)
print("WORKED %.0f s" % (time.time() - began), flush=True)
