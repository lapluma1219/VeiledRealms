#!/bin/bash
# 使用本机已安装的UE，不下载引擎。
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
UE="${UE_ROOT:-$HOME/Applications/UE_5.8}"
mkdir -p "$ROOT/Saved/Logs"
"$UE/Engine/Build/BatchFiles/Mac/Build.sh" ForgeTheBladeEditor Mac Development "-Project=$ROOT/ForgeTheBlade.uproject" -WaitMutex -NoHotReload 2>&1 | tee "$ROOT/Saved/Logs/EditorBuild.log"
