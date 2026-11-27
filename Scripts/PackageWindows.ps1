param(
    [Parameter(Mandatory=$true)][string]$EngineRoot,
    [string]$OutputDirectory = ""
)
$ErrorActionPreference = "Stop"
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$ProjectFile = Join-Path $ProjectRoot "ForgeTheBlade.uproject"
$RunUAT = Join-Path $EngineRoot "Engine\Build\BatchFiles\RunUAT.bat"
if (!(Test-Path $RunUAT)) { throw "RunUAT.bat not found. Supply a Windows Unreal Engine 5.8.4 installation." }
if ($env:OS -ne "Windows_NT") { throw "Run this script on Windows." }
if (!$OutputDirectory) { $OutputDirectory = Join-Path $ProjectRoot "Packaged\Windows" }
$OutputDirectory = [IO.Path]::GetFullPath($OutputDirectory)
New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null
$LogDirectory = Join-Path $ProjectRoot "Saved\Logs"
New-Item -ItemType Directory -Force -Path $LogDirectory | Out-Null
$Arguments = @("BuildCookRun", "-project=$ProjectFile", "-noP4", "-platform=Win64", "-clientconfig=Shipping", "-build", "-cook", "-map=/Engine/Maps/Entry", "-stage", "-pak", "-package", "-prereqs", "-archive", "-archivedirectory=$OutputDirectory", "-unattended", "-utf8output")
& $RunUAT @Arguments 2>&1 | Tee-Object -FilePath (Join-Path $LogDirectory "PackageWindows.log")
if ($LASTEXITCODE -ne 0) { throw "Windows build failed. See Saved/Logs/PackageWindows.log." }
Write-Host "Packaged files: $OutputDirectory"
Write-Host "Before distributing, test on Windows: launch, Chinese text, card art, combat, three floors, save/resume, and end-of-run cleanup."
