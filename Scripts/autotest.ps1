# Runs the scripted play-through and stores screenshots in Saved\AutoTest.
# Usage: powershell -File Scripts\autotest.ps1 [-Extra "-SoraIsland=2"]
param([string]$Extra = "-SoraIsland=1")
$ue = "C:\Users\Acer\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe"
$root = Resolve-Path (Join-Path $PSScriptRoot "..")
$shots = Join-Path $root "Saved\AutoTest"
New-Item -ItemType Directory -Force $shots | Out-Null
Get-ChildItem $shots -Filter *.png -ErrorAction SilentlyContinue | Remove-Item -Force
$log = "AutoTest.log"
$p = Start-Process $ue -ArgumentList "`"$root\SoraNoSekai.uproject`"", "-game", "-windowed", "-ResX=1600", "-ResY=900",
    "-SoraAutoTest", $Extra, "-SoraShots=`"$shots`"", "-log=$log", "-unattended", "-nosplash" -PassThru
if (-not $p.WaitForExit(600000)) { $p.Kill(); "TIMEOUT" }
Select-String -Path (Join-Path $root "Saved\Logs\$log") -Pattern 'AUTOTEST|LogSora|Error:|Fatal|Ensure' |
    Select-Object -Last 40 | ForEach-Object { $_.Line }
Get-ChildItem $shots -Filter *.png | ForEach-Object { $_.FullName }
