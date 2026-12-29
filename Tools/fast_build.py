"""Builds the game with several compilers at once, on a PC whose memory is mostly taken by other programs.

Unreal's own build tool goes down to one file at a time as soon as 80 % of the commit limit is in use, whatever is still
free in gigabytes. This asks it for its list of outdated steps, runs the compile steps with a limit in gigabytes, and lets
it finish the rest (linking, and anything it still finds outdated), so the result is checked by the real tool.

  python fast_build.py <project.uproject> <log file> [--target GloamdelveEditor] [--most 10] [--keep 14]
"""
import argparse, ctypes, json, os, subprocess, sys, time

ENGINE = os.path.join(os.path.expanduser("~"), "Epic Games", "UE_5.9", "Engine")
EACH = 3.0          # GB one compiler may grow to
BELOW_NORMAL = 0x00004000


class Memory(ctypes.Structure):
    _fields_ = [("length", ctypes.c_ulong), ("load", ctypes.c_ulong)] + [(n, ctypes.c_ulonglong) for n in
        ("phys", "phys_free", "commit", "commit_free", "virt", "virt_free", "ext")]


def free_gb():
    m = Memory(); m.length = ctypes.sizeof(m)
    ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(m))
    return min(m.commit_free, m.phys_free * 4) / 2**30


def tool(args, log):
    line = [ENGINE + r"\Build\BatchFiles\Build.bat", args.target, "Win64", "Development", "-Project=" + args.project,
            "-WaitMutex", "-NoHotReloadFromIDE", "-MaxParallelActions=4"] + args.more
    return subprocess.call(line, stdout=log, stderr=subprocess.STDOUT)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("project"); p.add_argument("log"); p.add_argument("--target", default="GloamdelveEditor")
    p.add_argument("--most", type=int, default=10); p.add_argument("--keep", type=float, default=14.0)
    args = p.parse_args(); args.project = os.path.abspath(args.project)
    began = time.time()
    steps_file = os.path.abspath(args.log) + ".steps.json"
    if os.path.exists(steps_file): os.remove(steps_file)
    with open(args.log, "w", encoding="utf-8", errors="replace") as log:
        args.more = ["-WriteOutdatedActions=" + steps_file]
        code = tool(args, log)
        if code or not os.path.exists(steps_file):
            print(f"the list of steps failed: {code}"); return code or 1
        data = json.load(open(steps_file, encoding="utf-8-sig"))
        env = dict(os.environ); env.update(data.get("Environment", {}))
        steps = {a["Id"]: a for a in data["Actions"]}
        todo = {i: a for i, a in steps.items() if a["CommandPath"].lower().endswith("\\cl.exe")}
        print(f"{len(todo)} files to compile, {free_gb():.0f} GB free", flush=True)
        done, bad, running, lowest, widest = set(), [], {}, 999.0, 0
        inside = os.path.join(os.path.dirname(args.project), "Intermediate").lower()
        while todo or running:
            for i, (proc, out, start) in list(running.items()):
                if proc.poll() is None: continue
                del running[i]; out.seek(0); text = out.read().decode("utf-8", "replace"); out.close(); os.remove(out.name)
                log.write(f"[{time.time() - start:.0f} s] {text}\n"); log.flush()
                (done.add(i) if proc.returncode == 0 else bad.append(steps[i]["StatusDescription"]))
            free = free_gb(); lowest = min(lowest, free)
            young = sum(1 for _, _, start in running.values() if time.time() - start < 20)
            ready = [i for i, a in todo.items() if all(q in done or q not in steps for q in a["PrerequisiteActions"])]
            if ready and len(running) < args.most and (not running or free - EACH * (young + 1) > args.keep):
                i = ready[0]; a = todo.pop(i)
                for made in a["ProducedItems"]:              # as the real tool does, so a failure leaves nothing old behind
                    if made.lower().startswith(inside) and os.path.isfile(made): os.remove(made)
                out = open(f"{steps_file}.{i}.txt", "w+b")
                running[i] = (subprocess.Popen(f'"{a["CommandPath"]}" {a["CommandArguments"]}', cwd=a["WorkingDirectory"], env=env,
                                               stdout=out, stderr=subprocess.STDOUT, creationflags=BELOW_NORMAL), out, time.time())
                widest = max(widest, len(running)); time.sleep(0.3); continue
            if not running: break                            # what is left waits for something that failed, or for the real tool
            time.sleep(0.5)
        print(f"compiled {len(done)}, failed {len(bad)}, after {time.time() - began:.0f} s; {widest} at once, lowest free {lowest:.0f} GB", flush=True)
        if bad: return 6
        args.more = []
        code = tool(args, log)
        print(f"the build tool's own check and linking: exit {code}, {time.time() - began:.0f} s in all")
        return code


if __name__ == "__main__":
    sys.exit(main())
