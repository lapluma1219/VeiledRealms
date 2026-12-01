#!/usr/bin/env python3
"""无鼠标/键盘注入：以专用参数构造指定页面，真实Metal渲染后自动退出。"""
from pathlib import Path
import subprocess
import shutil
import sys
import plistlib

root = Path(__file__).resolve().parent.parent
app = Path(sys.argv[1]) if len(sys.argv) > 1 else next((Path.home() / "Desktop/VeiledRealms-Mac").rglob("*.app"))
with (app / "Contents/Info.plist").open("rb") as stream:
    info = plistlib.load(stream)
exe = app / "Contents/MacOS" / info["CFBundleExecutable"]
saved_dirs = [Path.home() / "Library/Containers" / info["CFBundleIdentifier"] / "Data/Library/Application Support/Epic/VeiledRealms/Saved", Path.home() / "Library/Application Support/Epic/VeiledRealms/Saved"]
logs = root / "Saved/Logs"
shots = root / "Saved/PackagedScreenshots"
logs.mkdir(parents=True, exist_ok=True)
shots.mkdir(parents=True, exist_ok=True)
for view in (sys.argv[2:] or ["Map", "Plan", "Reward", "Event", "MageRole", "MagePlan", "Keyword", "MageMany", "MageBook", "MageEvent", "MageRest", "PriestRole", "PriestPlan", "PriestBook", "PriestSpirit"]):
    log = logs / ("FinalPackaged-" + view + ".log")
    candidates = [directory / "Screenshots" / ("Smoke-" + view + ".png") for directory in saved_dirs]
    previous_times = {str(p): p.stat().st_mtime_ns if p.exists() else 0 for p in candidates}
    with log.open("w") as out:
        result = subprocess.run([str(exe), "-windowed", "-ResX=1440", "-ResY=900", "-unattended", "-nosplash", "-nosound", "-VeiledRealmsSmoke=" + view], stdout=out, stderr=subprocess.STDOUT, timeout=150)
    print(view, "退出码", result.returncode, flush=True)
    if result.returncode:
        raise SystemExit(result.returncode)
    text = log.read_text(errors="replace")
    if "Ensure condition failed:" in text or "Fatal error:" in text:
        raise SystemExit("引擎错误，查看日志：" + str(log))
    paths = [line.split("VeiledRealms save path: ", 1)[1] for line in text.splitlines() if "VeiledRealms save path: " in line]
    if paths:
        source = Path(paths[-1]).parent / "Screenshots" / ("Smoke-" + view + ".png")
    else:
        # Shipping默认关闭文件日志，直接检查应用自己的标准沙盒输出。
        fresh = [p for p in candidates if p.exists() and p.stat().st_mtime_ns > previous_times[str(p)]]
        if not fresh:
            raise SystemExit("未发现本次生成的截图，不能用旧图冒充验证")
        source = fresh[0]
    if not source.exists():
        raise SystemExit("截图未生成：" + str(source))
    shutil.copy2(source, shots / source.name)
print("所选页面的独立app渲染与截图检查完成；不等于人工点击试玩。")
