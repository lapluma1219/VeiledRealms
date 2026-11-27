#!/bin/bash
# 纯规则检查和真实引擎自动化为两个独立验收层。
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
UE="${UE_ROOT:-$HOME/Applications/UE_5.8}"
mkdir -p "$ROOT/Saved/Logs"
python3 "$ROOT/Tests/SaveMigrationTests.py"
clang++ -std=c++17 -O2 "$ROOT/Tests/RulesTests.cpp" -o "$ROOT/Saved/RulesTests"
"$ROOT/Saved/RulesTests" | tee "$ROOT/Saved/Logs/RulesTests.log"
"$UE/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "$ROOT/VeiledRealms.uproject" -unattended -nullrhi -nosound -nosplash '-ExecCmds=Automation RunTests VeiledRealms.Rules' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$ROOT/Saved/AutomationReport" "-abslog=$ROOT/Saved/Logs/EngineAutomation.log"
