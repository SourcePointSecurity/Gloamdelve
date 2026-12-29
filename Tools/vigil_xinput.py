"""Read a Windows game's XInput pads without injecting keys or starting vibration.
Print per-device counts and ranges only. Run while verifying an attached controller.
"""
import argparse
import ctypes as ct
import json
import math
from pathlib import Path
import sys
import time


class Pad(ct.Structure):
    _fields_ = [("keys", ct.c_uint16), ("lt", ct.c_uint8), ("rt", ct.c_uint8),
                ("lx", ct.c_int16), ("ly", ct.c_int16), ("rx", ct.c_int16), ("ry", ct.c_int16)]


class State(ct.Structure):
    _fields_ = [("packet", ct.c_uint32), ("pad", Pad)]


class Capabilities(ct.Structure):
    _fields_ = [("device", ct.c_uint8), ("subtype", ct.c_uint8), ("flags", ct.c_uint16),
                ("pad", Pad), ("left_motor", ct.c_uint16), ("right_motor", ct.c_uint16)]


def magnitude(x, y):
    return round(100 * min(1, math.hypot(x, y) / 32767), 2)


def read(seconds, hz):
    if sys.platform != "win32":
        raise SystemExit("The XInput runtime requires Windows.")
    assert ct.sizeof(State) == 16 and ct.sizeof(Capabilities) == 20
    lib = ct.WinDLL("xinput1_4.dll")
    lib.XInputGetState.argtypes = (ct.c_uint32, ct.POINTER(State))
    lib.XInputGetCapabilities.argtypes = (ct.c_uint32, ct.c_uint32, ct.POINTER(Capabilities))
    start = time.perf_counter()
    series = {}
    live = []
    for slot in range(4):
        caps = Capabilities()
        if lib.XInputGetCapabilities(slot, 0, ct.byref(caps)) == 0:
            series[slot] = dict(type=caps.device, subtype=caps.subtype,
                                samples=0, changes=0, disconnects=0, errors=0, button_mask=0,
                                left_stick_max_pct=0, right_stick_max_pct=0, left_trigger=0, right_trigger=0)
            live.append(slot)
    last = {}
    count = max(1, int(seconds * hz))
    for frame in range(count if live else 0):
        for slot in live:
            reading = State()
            code = lib.XInputGetState(slot, ct.byref(reading))
            row = series[slot]
            if code != 0:
                row["disconnects" if code == 1167 else "errors"] += 1
                continue
            pad = reading.pad
            row["samples"] += 1
            row["changes"] += int(slot in last and reading.packet != last[slot])
            last[slot] = reading.packet
            row["button_mask"] |= pad.keys
            row["left_stick_max_pct"] = max(row["left_stick_max_pct"], magnitude(pad.lx, pad.ly))
            row["right_stick_max_pct"] = max(row["right_stick_max_pct"], magnitude(pad.rx, pad.ry))
            row["left_trigger"] = max(row["left_trigger"], pad.lt)
            row["right_trigger"] = max(row["right_trigger"], pad.rt)
        time.sleep(max(0, start+(frame+1)/hz-time.perf_counter()))
    return {"seconds":round(time.perf_counter()-start, 3), "rate":hz, "pads":series}


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--seconds", type=float, default=10)
    cli.add_argument("--hz", type=int, default=60)
    cli.add_argument("--out", type=Path)
    args = cli.parse_args()
    assert 0 < args.seconds <= 120 and 1 <= args.hz <= 250
    result = read(args.seconds, args.hz)
    record = json.dumps(result, indent=2)
    print(record)
    if args.out:
        args.out.write_text(record, encoding="utf-8")
    if not result["pads"] or any(row["disconnects"] or row["errors"] for row in result["pads"].values()):
        raise SystemExit(1)
