"""Windows-only local installer tests. No game, real download or admin access.

Run from the checkout with: python -B Tools/release/test_installer.py
Only disposable copies of the BAT can run. All their URLs point to loopback.
"""
import hashlib
import io
import os
from pathlib import Path
import subprocess
import tempfile
import threading
import zipfile
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

SCRIPT = "Install-Gloamdelve.bat"
LIVE = "https://github.com/SourcePointSecurity/Gloamdelve/releases/download/v2.0/"
FOLDER = "Gloamdelve 2.0"
ZIP = "Gloamdelve-2.0-Windows-x64.zip"
SUMS = "SHA256SUMS.txt"
CACHE = ".gloamdelve-2.0-download"
FILES = {
    "Gloamdelve.exe": b"Not executable. Installer test only.",
    "Gloamdelve/Binaries/Win64/Gloamdelve-Win64-Shipping.exe": b"Fixture",
    "Gloamdelve/Content/Paks/Gloamdelve-Windows.ucas": bytes(range(256)) * 512,
    "WHAT'S NEW.html": b"Spaces, apostrophes & extensions",
    "FieldGuide/part [2].webp": b"Small model",
    "Engine/Sub File": b"",
}
PARTS = [ZIP + ".%03d" % i for i in range(1, 9)]


def packed(files):
    blob = io.BytesIO()
    with zipfile.ZipFile(blob, "w", compression=zipfile.ZIP_STORED) as archive:
        for path, value in files.items():
            with archive.open(FOLDER + "/" + path, "w", force_zip64=True) as out:
                out.write(value)
    raw = blob.getvalue()
    size = (len(raw) + 7) // 8
    items = {ZIP: raw, "unrelated.zip": b"Another release asset"}
    for i, name in enumerate(PARTS):
        items[name] = raw[i * size:(i + 1) * size]
    assert items[PARTS[-1]]
    items[SUMS] = "".join(hashlib.sha256(buf).hexdigest() + "  " + name + "\n"
                          for name, buf in items.items()).encode("ascii")
    return items, size


DATA, STEP = packed(FILES)


class LocalDownload(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_GET(self):
        name = self.path[1:]
        if name not in DATA or name == ZIP:
            self.send_error(404)
            return
        span = self.headers.get("Range", "")
        self.server.calls.append((name, span))
        offset = int(span[6:-1]) if span else 0
        body = DATA[name][offset:]
        if not body:
            self.send_error(416)
            return
        self.send_response(206 if span else 200)
        if span:
            self.send_header("Content-Range", f"bytes {offset}-{len(DATA[name])-1}/{len(DATA[name])}")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        if name == self.server.corrupt:
            self.server.corrupt = None
            body = bytes([body[0] ^ 1]) + body[1:]
        if name == self.server.cut:
            self.server.cut = None
            body = body[:2048]  # A real interrupted response, shorter than announced.
        self.wfile.write(body)


def sample(parent, name, base):
    case = parent / name
    case.mkdir()
    script = Path(__file__).with_name(SCRIPT).read_text(encoding="ascii")
    assert script.count(LIVE) == 1 and script.count("1992294400") == 1
    script = script.replace(LIVE, base).replace("1992294400", str(STEP))
    script = script.replace("'=https'", "'=http'").replace("'--retry', '3'", "'--retry', '0'")
    assert LIVE not in script and "https://" not in script and base in script
    (case / SCRIPT).write_text(script, encoding="ascii")
    return case


def run(case, expected=0):
    env = dict(os.environ, GLOAMDELVE_NO_PAUSE="1", NO_PROXY="127.0.0.1")
    result = subprocess.run([os.environ["ComSpec"], "/d", "/c", SCRIPT], cwd=case, env=env,
                            stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            timeout=45, encoding="utf-8", errors="replace")
    assert result.returncode == expected, (case.name, result.returncode, result.stdout[-2400:])
    return result.stdout


def assert_game(case):
    for path, expected in FILES.items():
        assert (case / FOLDER / path).read_bytes() == expected, (case.name, path)
    assert not (case / CACHE).exists(), "Unexpected setup cache after success"


def demo(parent, server):
    base = f"http://127.0.0.1:{server.server_port}/"
    case = sample(parent, "manual [8] & more !", base)
    for name in [SUMS] + PARTS:
        (case / name).write_bytes(DATA[name])
    run(case)
    assert_game(case)
    for name in [SUMS] + PARTS:
        assert (case / name).read_bytes() == DATA[name]
    assert not server.calls
    print("PASS manual split, paths, root and all files", flush=True)
    untouched = case / FOLDER / "my-save.sav"
    untouched.write_bytes(b"mine")
    assert "already here" in run(case)
    assert untouched.read_bytes() == b"mine"
    assert not server.calls
    print("PASS second launch leaves installation alone", flush=True)

    case = sample(parent, "network", base)
    server.cut = PARTS[2]
    assert "Download failed" in run(case, 1)
    assert not (case / FOLDER).exists()
    pending = case / CACHE / (ZIP + ".partial")
    assert pending.read_bytes() == DATA[ZIP][:STEP * 2]
    # Simulate a second interruption while appending part 3.
    with pending.open("ab") as extra:
        extra.write(b"unfinished copy")
    run(case)
    assert_game(case)
    requests = [item for item in server.calls if item[0] != SUMS]
    assert requests == [(name, "") for name in PARTS[:3]] + [
        (PARTS[2], "bytes=2048-")] + [(name, "") for name in PARTS[3:]], requests
    print("PASS interrupted transfer, byte-range resume and partial append", flush=True)
    server.calls.clear()

    case = sample(parent, "corrupt network", base)
    server.corrupt = PARTS[4]
    assert "failed verification" in run(case, 1)
    assert not (case / FOLDER).exists()
    # Simulate damage in a completed chunk. Rebuild starting with that chunk.
    with (case / CACHE / (ZIP + ".partial")).open("r+b") as out:
        out.seek(2 * STEP)
        out.write(b"corrupt cache")
    server.calls.clear()
    run(case)
    assert_game(case)
    assert [name for name, _ in server.calls if name != SUMS] == PARTS[2:]
    print("PASS bad response and corrupt prefix corrected from first bad slice", flush=True)
    server.calls.clear()

    case = sample(parent, "local complete ZIP", base)
    for name in [SUMS, ZIP]:
        (case / name).write_bytes(DATA[name])
    run(case)
    assert_game(case)
    assert (case / ZIP).read_bytes() == DATA[ZIP]
    print("PASS complete local ZIP", flush=True)

    case = sample(parent, "existing", base)
    (case / FOLDER).mkdir()
    sentinel = case / FOLDER / "save.sav"
    sentinel.write_bytes(b"keep")
    assert "already exists" in run(case, 1)
    assert sentinel.read_bytes() == b"keep"
    assert not (case / CACHE).exists()
    print("PASS unrelated game folder preserved", flush=True)

    case = sample(parent, "unrelated cache", base)
    foreign = case / CACHE
    foreign.mkdir()
    sentinel = foreign / (ZIP + ".partial")
    sentinel.write_bytes(b"unrelated data")
    (case / SUMS).write_bytes(DATA[SUMS])
    assert "Unrecognized folder" in run(case, 1)
    assert sentinel.read_bytes() == b"unrelated data"
    assert not (case / FOLDER).exists()
    print("PASS unrecognized directory and existing file preserved", flush=True)

    case = sample(parent, "bad part", base)
    for name in [SUMS] + PARTS:
        (case / name).write_bytes(DATA[name])
    wrong = case / PARTS[4]
    bad = bytes([DATA[PARTS[4]][0] ^ 1]) + DATA[PARTS[4]][1:]
    wrong.write_bytes(bad)
    assert "Bad local part" in run(case, 1)
    assert wrong.read_bytes() == bad and not (case / FOLDER).exists()
    wrong.write_bytes(DATA[PARTS[4]])
    run(case)
    assert_game(case)
    print("PASS bad manual part rejected, preserved, then resumed", flush=True)

    case = sample(parent, "failed checksum", base)
    for name in PARTS:
        (case / name).write_bytes(DATA[name])
    (case / SUMS).write_bytes(b"f" * 64 + DATA[SUMS][64:])
    assert "Combined ZIP checksum mismatch" in run(case, 1)
    assert not (case / FOLDER).exists()
    print("PASS combined checksum required", flush=True)

    case = sample(parent, "missing checksum", base)
    (case / SUMS).write_bytes(DATA[SUMS].split(b"\n", 1)[1])
    assert "Missing or invalid" in run(case, 1)
    (case / SUMS).write_bytes(DATA[SUMS] + DATA[SUMS])
    assert "Duplicate checksum" in run(case, 1)
    assert not (case / FOLDER).exists()
    print("PASS missing and duplicate checksum rejected", flush=True)

    case = sample(parent, "bad archive CRC", base)
    # Supply a wrong file body with unchanged ZIP CRC but matching external SHA.
    damaged = DATA[ZIP].replace(b"Not executable.", b"Bad executable.", 1)
    assert len(damaged) == len(DATA[ZIP]) and damaged != DATA[ZIP]
    (case / ZIP).write_bytes(damaged)
    digest = hashlib.sha256(damaged).hexdigest().encode("ascii")
    (case / SUMS).write_bytes(digest + DATA[SUMS][64:])
    assert "Extraction failed" in run(case, 1)
    assert not (case / FOLDER).exists()
    assert (case / ZIP).read_bytes() == damaged
    for name in [ZIP, SUMS]:
        (case / name).write_bytes(DATA[name])
    run(case)
    assert (case / FOLDER / "Gloamdelve.exe").read_bytes() == FILES["Gloamdelve.exe"]
    print("PASS tar error leaves no partial game and a retry succeeds", flush=True)

    for title, entries, text in [
        ("wrong package", {"wrong.txt": b"not a game"}, "Missing in game archive"),
        ("traversal", dict(FILES, **{"../elsewhere": b"bad path"}), "Unexpected entry"),
    ]:
        case = sample(parent, title, base)
        data, _ = packed(entries)
        for name in [SUMS, ZIP]:
            (case / name).write_bytes(data[name])
        assert text in run(case, 1)
        assert not (case / FOLDER).exists()
        assert not (case / "elsewhere").exists()
    assert not server.calls
    print("PASS wrong package and unsafe ZIP path rejected", flush=True)


if __name__ == "__main__":
    if os.name != "nt":
        raise SystemExit("Tests require built-in Windows PowerShell, curl.exe and tar.exe.")
    with ThreadingHTTPServer(("127.0.0.1", 0), LocalDownload) as server:
        server.calls, server.cut, server.corrupt = [], None, None
        threading.Thread(target=server.serve_forever, daemon=True).start()
        try:
            temp = Path(tempfile.gettempdir()).resolve()
            with tempfile.TemporaryDirectory(prefix="GD-test-", dir=temp) as scratch:
                path = Path(scratch).resolve()
                assert path.parent == temp and path.name.startswith("GD-test-")
                demo(path, server)
        finally:
            server.shutdown()
