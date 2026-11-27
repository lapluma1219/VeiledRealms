#!/usr/bin/env python3
"""在应用关闭时运行；只复制一次旧版存档，不覆盖新版进度，不改动旧版 Demo。"""
from pathlib import Path
import argparse
import shutil


def migrate(home):
    library = home / "Library"
    roots = [library / "Containers/com.YourCompany.ForgeTheBlade/Data/Library/Application Support/Epic",
             library / "Application Support/Epic"]
    targets = [library / "Containers/com.YourCompany.VeiledRealms/Data/Library/Application Support/Epic",
               library / "Application Support/Epic"]
    for source_root, target_root in zip(roots, targets):
        destination = target_root / "VeiledRealms/Saved"
        marker = destination / ".legacy-migrated"
        if marker.exists():
            continue
        new_save = destination / "VeiledRealmsRun-v3.sav"
        if new_save.exists():
            marker.write_text("Existing new save; legacy import disabled.\n")
            continue
        for version in (3, 2):
            source = source_root / f"ForgeTheBlade/Saved/ForgeRun-v{version}.sav"
            if not source.exists():
                continue
            destination.mkdir(parents=True, exist_ok=True)
            target = destination / f"VeiledRealmsRun-v{version}.sav"
            if not target.exists():
                shutil.copy2(source, target)
            marker.write_text("Legacy import completed; do not import again.\n")
            print(f"已迁移：{source} → {target}")
            break


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--home", type=Path, default=Path.home(), help="用户目录（测试时可指定临时目录）")
    migrate(parser.parse_args().home)
