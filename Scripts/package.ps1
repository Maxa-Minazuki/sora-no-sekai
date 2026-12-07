# Builds a standalone Windows game: Build\Windows\SoraNoSekai.exe (Shipping, cooked, pak'ed).
# Usage: powershell -ExecutionPolicy Bypass -File Scripts\package.ps1     (editor must be closed)
$ue = "C:\Users\Acer\Epic Games\UE_5.8\Engine"
$root = Resolve-Path (Join-Path $PSScriptRoot "..")
$out = Join-Path $root "Build"
& "$ue\Build\BatchFiles\RunUAT.bat" BuildCookRun `
    "-project=$root\SoraNoSekai.uproject" -noP4 -platform=Win64 -clientconfig=Shipping `
    -build -cook -stage -pak -iostore -prereqs -archive "-archivedirectory=$out" -unattended -utf8output 2>&1 |
    Tee-Object -FilePath (Join-Path $root "Saved\package.log") |
    Select-String -Pattern 'BUILD SUCCESSFUL|BUILD FAILED|Error:|error C|AutomationTool exiting' |
    ForEach-Object { $_.Line }
Get-ChildItem $out -Recurse -Filter *.exe -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName }
