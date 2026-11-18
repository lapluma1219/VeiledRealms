#!/bin/bash
# 双击此脚本可运行未烘焙版本；发布试玩优先双击打包后的app。
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
UE="${UE_ROOT:-$HOME/Applications/UE_5.8}"
exec "$UE/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "$ROOT/ForgeTheBlade.uproject" -game -windowed -ResX=1440 -ResY=900
