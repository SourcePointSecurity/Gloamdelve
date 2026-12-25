"""Writes what Windows shows as the properties of the small program at the top of a release. Unreal copies it ready made, with its own names in it.

  python Tools/release/exe_properties.py <file.exe>

Names, version and copyright come from Config/DefaultGame.ini, as they do for the game itself. The icon is put in by Unreal's packaging.
"""
import ctypes, re, struct, sys
from ctypes import wintypes
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
LANGUAGE, VERSION = 0x0409, 16


def wishes():
    text = (ROOT / "Config/DefaultGame.ini").read_text(encoding="utf-8-sig")
    get = lambda name: m[1].strip() if (m := re.search(rf"(?m)^{name}=(.*)$", text)) else ""
    name, version = get("ProjectName"), get("ProjectVersion")
    return {"CompanyName": get("CompanyName"), "FileDescription": name, "FileVersion": version, "InternalName": name, "LegalCopyright": get("CopyrightNotice"),
            "OriginalFilename": name + ".exe", "ProductName": name, "ProductVersion": version}


def block(key, value=b"", kind=1, inside=(), many=None):
    """One node of the version tree: its length, the length and the kind of its value, its name, all on even borders of four."""
    out = key.encode("utf-16-le") + b"\0\0"
    out += b"\0" * (-(len(out) + 6) % 4) + value
    for one in inside:
        out += b"\0" * (-(len(out) + 6) % 4) + one
    return struct.pack("<HHH", len(out) + 6, len(value) if many is None else many, kind) + out


def resource(says):
    a, b, c, d = ([int(n) for n in re.findall(r"\d+", says["ProductVersion"])] + [0, 0, 0, 0])[:4]
    fixed = struct.pack("<13I", 0xFEEF04BD, 0x10000, a << 16 | b, c << 16 | d, a << 16 | b, c << 16 | d, 0x3F, 0, 0x40004, 1, 0, 0, 0)
    texts = [block(k, v.encode("utf-16-le") + b"\0\0", many=len(v) + 1) for k, v in says.items()]
    return block("VS_VERSION_INFO", fixed, 0, [
        block("StringFileInfo", inside=[block("040904b0", inside=texts)]),
        block("VarFileInfo", inside=[block("Translation", struct.pack("<HH", LANGUAGE, 1200), 0)])])


def stamp(exe):
    k = ctypes.WinDLL("kernel32", use_last_error=True)
    k.BeginUpdateResourceW.argtypes, k.BeginUpdateResourceW.restype = [wintypes.LPCWSTR, wintypes.BOOL], wintypes.HANDLE
    k.UpdateResourceW.argtypes = [wintypes.HANDLE, ctypes.c_void_p, ctypes.c_void_p, wintypes.WORD, ctypes.c_char_p, wintypes.DWORD]
    k.EndUpdateResourceW.argtypes = [wintypes.HANDLE, wintypes.BOOL]
    data = resource(wishes())
    at = k.BeginUpdateResourceW(str(exe), False)
    if not at: raise ctypes.WinError(ctypes.get_last_error())
    good = k.UpdateResourceW(at, VERSION, 1, LANGUAGE, data, len(data))
    why = ctypes.get_last_error()
    if not k.EndUpdateResourceW(at, not good) or not good: raise ctypes.WinError(why or ctypes.get_last_error())


if __name__ == "__main__":
    if len(sys.argv) != 2: sys.exit(__doc__)
    stamp(Path(sys.argv[1]))
    print("properties written:", wishes())
