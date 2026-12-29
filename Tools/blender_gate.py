"""Runs one Blender job when there is a free place and enough memory, so that many people can work beside each other.
python Tools\\blender_gate.py [--limit 900] [--need 14] -- --python Tools\\blender\\my_kit.py -- my arguments
At most two jobs run at once over the whole computer. Exit code: that of Blender, 90 = no place or no memory in an hour, 91 = stopped for time or memory.
Stops only the Blender it started itself."""
import ctypes, os, subprocess, sys, time, msvcrt
BLENDER = r"C:\Program Files\Blender Foundation\Blender 5.3\blender.exe"
PLACES = 2     # at normal priority; the computer is shared

class Memory(ctypes.Structure):
    _fields_ = [("size", ctypes.c_uint32), ("load", ctypes.c_uint32)] + [(n, ctypes.c_uint64) for n in ("phys", "phys_free", "commit", "commit_free", "virt", "virt_free", "ext")]

def free_gb():
    m = Memory(); m.size = ctypes.sizeof(m)
    ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(m))
    return m.commit_free / 2**30

def take_place():
    folder = os.path.join(os.environ["TEMP"], "gloam_blender_gate"); os.makedirs(folder, exist_ok=True)
    # While the game is being compiled the lead puts a file 'few' there: then one job at a time.
    for i in range(1 if os.path.exists(os.path.join(folder, "few")) else PLACES):
        f = open(os.path.join(folder, f"place{i}"), "a+")
        try:
            f.seek(0); msvcrt.locking(f.fileno(), msvcrt.LK_NBLCK, 1); return f
        except OSError:
            f.close()
    return None

def main():
    args, limit, need = sys.argv[1:], 900, 14.0
    while args and args[0] != "--":
        if args[0] == "--limit": limit = float(args[1])
        elif args[0] == "--need": need = float(args[1])
        else: sys.exit(__doc__)
        args = args[2:]
    end, place = time.time() + 3600, None
    # Optional courtesy hold for the long icon queue. Other art (including
    # animation repairs) can take both places until the named file goes away.
    staging = os.path.join(os.path.dirname(__file__), "..", "Saved", "pause_vigil_icons")
    low = any(os.path.basename(item) == "vigil_symbols_hd.py" for item in args)
    while True:
        if low and os.path.isfile(staging) and time.time()-os.stat(staging).st_mtime < 1500:
            time.sleep(3)
            continue
        place = place or take_place()
        if place and free_gb() >= need: break
        if time.time() > end: print(f"no place or less than {need} GB free for an hour"); return 90
        time.sleep(3)
    job = subprocess.Popen([BLENDER, "-b", "--factory-startup", "-t", "4", *args[1:]], creationflags=subprocess.NORMAL_PRIORITY_CLASS)
    began = time.time()
    limit = max(limit, 2700)    # the computer is shared: a job may be slow without being stuck
    while job.poll() is None:
        if free_gb() < 5 or time.time() - began > limit:
            job.kill(); job.wait(); print(f"stopped after {time.time()-began:.0f} s, {free_gb():.1f} GB free"); return 91
        time.sleep(1)
    print(f"Blender exit {job.returncode} after {time.time()-began:.0f} s"); return job.returncode

sys.exit(main())
