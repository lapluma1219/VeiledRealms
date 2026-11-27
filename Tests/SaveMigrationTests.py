"""Run with python3 Tests/SaveMigrationTests.py; never touches actual user saves."""
import importlib.util
from pathlib import Path
import tempfile
import unittest

spec = importlib.util.spec_from_file_location("migration", Path(__file__).resolve().parents[1] / "Scripts/迁移旧存档.py")
migration = importlib.util.module_from_spec(spec)
spec.loader.exec_module(migration)


class SaveMigrationTests(unittest.TestCase):
    def test_copy_preserves_source_and_never_overwrites_or_resurrects(self):
        with tempfile.TemporaryDirectory() as directory:
            home = Path(directory)
            root = home / "Library/Application Support/Epic"
            old = root / "ForgeTheBlade/Saved/ForgeRun-v3.sav"
            old.parent.mkdir(parents=True)
            old.write_text("old-progress")
            migration.migrate(home)
            new = root / "VeiledRealms/Saved/VeiledRealmsRun-v3.sav"
            self.assertEqual(new.read_text(), "old-progress")
            new.write_text("new-progress")
            migration.migrate(home)
            self.assertEqual(new.read_text(), "new-progress")
            new.unlink()
            migration.migrate(home)
            self.assertFalse(new.exists())
            self.assertEqual(old.read_text(), "old-progress")

    def test_v2_keeps_version_for_existing_game_upgrade(self):
        with tempfile.TemporaryDirectory() as directory:
            home = Path(directory)
            root = home / "Library/Application Support/Epic"
            old = root / "ForgeTheBlade/Saved/ForgeRun-v2.sav"
            old.parent.mkdir(parents=True)
            old.write_text("legacy-v2")
            migration.migrate(home)
            self.assertEqual((root / "VeiledRealms/Saved/VeiledRealmsRun-v2.sav").read_text(), "legacy-v2")


if __name__ == "__main__":
    unittest.main()
