"""Local tests for get_project.py. Run python -B Tools/release/test_get_project.py.

All fixture data is synthetic. Neither curl nor Unreal Engine is run.
"""
from __future__ import annotations

import contextlib
import hashlib
import io
import os
from pathlib import Path
import stat
import subprocess
import tempfile
import unittest
from unittest.mock import patch
import zipfile

if __package__:
    from . import get_project as gp
else:
    import get_project as gp


def packed(name: str, data: bytes = b"asset bytes") -> bytes:
    stream = io.BytesIO()
    with zipfile.ZipFile(stream, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr(name, data)
    return stream.getvalue()


def normal_files() -> dict[str, bytes]:
    files = {}
    for prefix, folder, suffix, count in [("art", "Content/Icons", "uasset", 12),
                                          ("sources", "Art/Export", "png", 7)]:
        for i in range(1, count + 1):
            files[f"Project-{prefix}-2.0-{i:02d}.zip"] = packed(f"{folder}/Asset_{i}.{suffix}")
    return files


class Installer(unittest.TestCase):
    def setUp(self):
        # With an explicit fixture root, leave the tiny examples for inspection.
        keep = os.environ.get("GLOAMDELVE_TEST_FIXTURES")
        if keep:
            self.tmp = Path(tempfile.mkdtemp(dir=keep))
        else:
            scratch = tempfile.TemporaryDirectory()
            self.addCleanup(scratch.cleanup)
            self.tmp = Path(scratch.name)
        self.project = self.tmp / "Test [project] !"
        self.project.mkdir()
        (self.project / "Gloamdelve.uproject").write_text("{}", encoding="ascii")
        self.cache = self.tmp / "work cache"
        self.cache.mkdir()
        self.files = normal_files()
        self.manifest = self.tmp / "test.tsv"
        self.first = next(iter(self.files))
        self.content = self.project / "Content/Icons/Asset_1.uasset"
        self.art = self.project / "Art/Export/Asset_7.png"
        self.curl = self.patched(gp.subprocess, "run")
        self.curl.side_effect = AssertionError("Network forbidden in local fixtures")
        self.patched(gp.shutil, "which", return_value="/fixture/curl")

    def patched(self, target, name, *args, **kwargs):
        mocked = patch.object(target, name, *args, **kwargs)
        self.addCleanup(mocked.stop)
        return mocked.start()

    def prepare(self, *, missing=""):
        lines = []
        for name, data in self.files.items():
            if name != missing:
                (self.cache / name).write_bytes(data)
            lines.append(f"{hashlib.sha256(data).hexdigest()}\t{len(data)}\t{name}\n")
        text = "".join(lines)
        self.manifest.write_bytes(text.replace("\n", "\r\n").encode("ascii"))
        self.patched(gp, "MANIFEST", self.manifest)
        self.patched(gp, "MANIFEST_SHA256", hashlib.sha256(text.encode("ascii")).hexdigest())

    def invoke(self, *flags, ok=True):
        output = io.StringIO()
        argv = ["--cache", str(self.cache), "--project", str(self.project), *flags]
        with contextlib.redirect_stdout(output), contextlib.redirect_stderr(output):
            status = gp.main(argv)
        self.assertEqual(status, 0 if ok else 1, output.getvalue())
        return output.getvalue()

    def test_pinned_manifest(self):
        self.assertEqual(len(gp.records(False)), 12)
        self.assertEqual(len(gp.records(True)), 19)
        self.prepare()
        self.manifest.write_text("replaced", encoding="ascii")
        self.assertIn("Unexpected manifest", self.invoke(ok=False))
        self.curl.assert_not_called()

    def test_no_checkout_needed_for_verify_only(self):
        self.prepare()
        self.project = self.tmp / "missing"
        self.assertIn("Verified 19", self.invoke("--verify-only", "--with-art", "--offline"))
        self.assertFalse(self.project.exists())
        self.assertIn("Missing directory", self.invoke("--offline", ok=False))
        self.curl.assert_not_called()

    def test_default_content_then_art_and_idempotence(self):
        self.prepare()
        self.assertIn("Added 12", self.invoke("--offline"))
        self.assertEqual(self.content.read_bytes(), b"asset bytes")
        self.assertFalse((self.project / "Art").exists())
        self.art.parent.mkdir(parents=True)
        self.art.write_bytes(b"asset bytes")
        self.assertIn("Added 6 files. Kept 13", self.invoke("--with-art", "--offline"))
        self.assertIn("Added 0 files. Kept 19", self.invoke("--with-art", "--offline"))
        self.curl.assert_not_called()

    def test_git_line_endings_are_preserved(self):
        name = "Art/Export/list.json"
        self.files["Project-sources-2.0-07.zip"] = packed(name, b"{\r\n}\r\n")
        self.prepare()
        dest = self.project / name
        dest.parent.mkdir(parents=True)
        dest.write_bytes(b"{\n}\n")
        self.assertIn("Kept 1 identical", self.invoke("--offline", "--with-art"))
        self.assertEqual(dest.read_bytes(), b"{\n}\n")
        dest.write_bytes(b"{\n }\n")
        self.assertIn("Local file differs", self.invoke("--offline", "--with-art", ok=False))
        self.assertEqual(dest.read_bytes(), b"{\n }\n")

    def test_local_edit_stops_all_writes(self):
        self.prepare()
        self.art.parent.mkdir(parents=True)
        self.art.write_bytes(b"local edits")  # same size
        self.assertIn("Local file differs", self.invoke("--offline", "--with-art", ok=False))
        self.assertEqual(self.art.read_bytes(), b"local edits")
        self.assertFalse(self.content.parent.exists())

    def test_no_offline_requests_or_cache_changes(self):
        self.prepare(missing=self.first)
        self.assertIn("Missing offline archive", self.invoke("--offline", ok=False))
        self.curl.assert_not_called()
        self.assertEqual(len(list(self.cache.iterdir())), 18)
        self.cache = self.tmp / "nonexistent"
        self.invoke("--offline", ok=False)
        self.assertFalse(self.cache.exists())

    def test_bad_cache_is_preserved(self):
        self.prepare()
        path = self.cache / self.first
        original = self.files[self.first]
        for message, broken in (("Wrong size", original[1:]), ("SHA-256", original[1:] + original[:1])):
            path.write_bytes(broken)
            self.assertIn(message, self.invoke(ok=False))
            self.assertEqual(path.read_bytes(), broken)
            self.assertFalse(self.content.parent.exists())
        self.curl.assert_not_called()

    def test_mocked_https_and_resume(self):
        self.prepare(missing=self.first)
        payload = self.files[self.first]

        def transfer(cmd, stdout):
            self.assertEqual(cmd[1], "-q")
            self.assertEqual(cmd[-1], gp.RELEASE + self.first)
            self.assertTrue(cmd[-1].startswith("https://"))
            for flag in ("--proto", "--proto-redir"):
                self.assertEqual(cmd[cmd.index(flag) + 1], "=https")
            if "--range" not in cmd:
                stdout.write(payload[:19])
                return subprocess.CompletedProcess(cmd, 18)
            self.assertIn("19-", cmd)
            stdout.write(payload[19:])
            return subprocess.CompletedProcess(cmd, 0)

        self.curl.side_effect = transfer
        self.assertIn("Download interrupted", self.invoke(ok=False))
        self.assertFalse((self.cache / self.first).exists())
        self.assertIn("Added 12", self.invoke())
        self.assertEqual((self.cache / self.first).read_bytes(), payload)
        self.assertEqual(self.curl.call_count, 2)

    def test_archive_collision(self):
        self.files["Project-art-2.0-12.zip"] = packed("Content/icons/asset_1.uasset")
        self.prepare()
        self.assertIn("inconsistent archive path", self.invoke("--offline", ok=False))
        self.assertFalse(self.content.parent.exists())

    def test_unsafe_archive_paths(self):
        for bad in ("../asset.uasset", "/Content/asset.uasset", "Content/../../escape.uasset",
                    "Content/./asset.uasset", "Art/Export/asset.png", "Content/CON.uasset",
                    "Content/asset.uasset:stream", "Content//asset.uasset", "Content/asset.sav",
                    "Content/Saved/file.uasset", "Content/Bad./file.uasset", "Content/file\0x.uasset",
                    "Content\\Bad\\leaf.uasset", "Content/left.exe", "Content/C:/file.uasset"):
            with self.subTest(path=bad), self.assertRaises(gp.ProjectError):
                gp.safe_member(zipfile.ZipInfo(bad), "Content")
        for mode in (stat.S_IFLNK << 16, stat.S_IFIFO << 16, 0x400):
            bad = zipfile.ZipInfo("Content/Asset.uasset")
            bad.external_attr = mode
            with self.assertRaises(gp.ProjectError):
                gp.safe_member(bad, "Content")
        self.files[self.first] = packed("Content/../../elsewhere.uasset")
        self.prepare()
        self.invoke("--offline", ok=False)
        self.assertFalse((self.tmp / "elsewhere.uasset").exists())

    def test_protected_directories(self):
        save = self.project / "Saved/SaveGames"
        save.mkdir(parents=True)
        (save / "hero.sav").write_bytes(b"mine")
        self.cache = save
        self.invoke(ok=False)
        self.curl.assert_not_called()
        self.assertEqual([p.name for p in save.iterdir()], ["hero.sav"])

    def test_reparse_point_and_link_handling(self):
        # Exercise the Windows branch even without symbolic-link privileges.
        with patch.object(Path, "lstat") as probe:
            probe.return_value.st_mode = stat.S_IFDIR
            probe.return_value.st_file_attributes = 0x400
            with self.assertRaises(gp.ProjectError):
                gp.inspect_path(self.tmp, folder=True)
            probe.return_value.st_mode = stat.S_IFLNK
            probe.return_value.st_file_attributes = 0
            with self.assertRaises(gp.ProjectError):
                gp.inspect_path(self.tmp, folder=True)
        self.prepare()
        outside = self.tmp / "outside"
        outside.mkdir()
        try:
            (self.project / "Content").symlink_to(outside, target_is_directory=True)
        except OSError:
            # Most Windows installations require elevation to create symlinks.
            return
        self.assertIn("reparse point", self.invoke("--offline", ok=False))
        self.assertEqual(list(outside.iterdir()), [])

    def test_late_edit_is_never_replaced(self):
        existing = self.project / "edited.uasset"
        existing.write_bytes(b"local")
        staged = self.tmp / "new"
        staged.write_bytes(b"release")
        with self.assertRaises(FileExistsError):
            gp.publish_new(staged, existing)
        self.assertEqual(existing.read_bytes(), b"local")

    def test_help_and_required_cache(self):
        with contextlib.redirect_stdout(io.StringIO()), self.assertRaises(SystemExit) as help_call:
            gp.main(["--help"])
        self.assertEqual(help_call.exception.code, 0)
        with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit) as invalid:
            gp.main([])
        self.assertEqual(invalid.exception.code, 2)


if __name__ == "__main__":
    unittest.main(verbosity=2)
