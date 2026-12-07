# Put kaito.png, saigo.png, tsukiyomi.png into SourceArt\Portraits, close the editor and run:
#   powershell -ExecutionPolicy Bypass -File Scripts\import_portraits.ps1
$ue = "C:\Users\Acer\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$root = Resolve-Path (Join-Path $PSScriptRoot "..")
& $ue "$root\SoraNoSekai.uproject" -run=pythonscript -script="$root\Scripts\import_portraits.py" -unattended -nosplash -nop4 2>&1 |
    Select-String -Pattern 'SORA: portrait' | ForEach-Object { $_.Line }
