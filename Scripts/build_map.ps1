# Rebuilds materials + TestArena via the Python commandlet (editor must be closed).
$ue = "C:\Users\Acer\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$root = Resolve-Path (Join-Path $PSScriptRoot "..")
# The map is regenerated from code, so the old file can simply be removed.
Remove-Item "$root\Content\Maps\TestArena.umap" -Force -ErrorAction SilentlyContinue
& $ue "$root\SoraNoSekai.uproject" -run=pythonscript -script="$root\Scripts\build_test_arena.py" -unattended -nosplash -nop4 2>&1 |
    Select-String -Pattern 'SORA:|Error|Traceback|LogPython: Warning|Success -|failed' |
    ForEach-Object { $_.Line }
