"""Exercise handoff and recovery paths using a private temporary game folder."""
from pathlib import Path
from tempfile import TemporaryDirectory
from release.portable import inventory, pack, verify
import unittest
from zipfile import ZipFile


class TestPortable(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.base = Path(tmp.name)
        self.game = self.base / "Gloamdelve 2.0"
        self.game.mkdir()
        self.exe = self.game / "Gloamdelve.exe"
        self.exe.write_bytes(b"test launcher")
        self.art = self.game / "Atlas" / "Test art.webp"
        self.art.parent.mkdir()
        self.art.write_bytes(b"fixture" * 700000)
        self.archive = self.base / "example.zip"

    def test_archive(self):
        files = inventory(self.game)
        pack(files, self.archive)
        verify(files, self.archive)
        self.assertFalse(self.archive.with_suffix(".zip.partial").exists())
        with ZipFile(self.archive) as f:
            self.assertEqual(f.read("Gloamdelve 2.0/Atlas/Test art.webp"), self.art.read_bytes())
            self.assertEqual(len(f.namelist()), 2)
        with self.assertRaises(FileExistsError):
            pack(files, self.archive)
        self.exe.write_bytes(b"new build")
        with self.assertRaisesRegex(ValueError, "differs"):
            verify(files, self.archive)
        with self.archive.open("ab") as f:
            f.write(b"extra")
        with self.assertRaisesRegex(ValueError, "checksum"):
            verify(files, self.archive)

    def test_leftovers(self):
        for name in ["hero.sav", "game.pdb", "game.log", "unfinished.tmp", "Saved/note.txt"]:
            path = self.game / name
            path.parent.mkdir(exist_ok=True)
            path.write_bytes(b"example")
            with self.assertRaises(ValueError):
                inventory(self.game)
            path.unlink()

    def test_partial(self):
        partial = self.archive.with_suffix(".zip.partial")
        partial.write_bytes(b"earlier")
        with self.assertRaises(FileExistsError):
            pack(inventory(self.game), self.archive)
        self.assertEqual(partial.read_bytes(), b"earlier")


if __name__ == "__main__":
    unittest.main()
