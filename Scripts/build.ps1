# Compiles the editor module. Usage: powershell -File Scripts\build.ps1
$ue = "C:\Users\Acer\Epic Games\UE_5.8\Engine"
$proj = Join-Path $PSScriptRoot "..\SoraNoSekai.uproject" | Resolve-Path
& "$ue\Build\BatchFiles\Build.bat" SoraNoSekaiEditor Win64 Development "-Project=$proj" -WaitMutex -NoHotReload 2>&1 |
    Select-String -Pattern 'error|warning C4[0-9]+: .*SoraNoSekai|Result:' |
    Where-Object { $_.Line -notmatch 'Engine\\Source' } |
    ForEach-Object { $_.Line }
