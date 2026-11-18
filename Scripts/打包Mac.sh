#!/bin/bash
# 产物在仓库之外，避免把引擎二进制提交到Git。
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
UE="${UE_ROOT:-$HOME/Applications/UE_5.8}"
OUT="${1:-$HOME/Desktop/ForgeTheBlade-Mac-Shipping}"
CONFIG="${BUILD_CONFIG:-Shipping}"
mkdir -p "$ROOT/Saved/Logs"
"$UE/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun "-project=$ROOT/ForgeTheBlade.uproject" -noP4 -platform=Mac "-clientconfig=$CONFIG" -build -cook -map=/Engine/Maps/Entry -stage -pak -package -archive "-archivedirectory=$OUT" -unattended -utf8output 2>&1 | tee "$ROOT/Saved/Logs/BuildCookRun.log"
