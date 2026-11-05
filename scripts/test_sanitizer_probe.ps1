param(
    [string]$Preset = "ninja-debug"
)
Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"
$workspaceRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$testRunner = Join-Path $workspaceRoot "build/$Preset/engine_test_runner.exe"
if (-not (Test-Path -LiteralPath $testRunner -PathType Leaf)) {
    throw "Test runner binary not found: $testRunner"
}
$proc = Start-Process -FilePath $testRunner -ArgumentList "--probe-ubsan" -NoNewWindow -Wait -PassThru
if ($Preset -eq "ninja-asan-ubsan") {
    if ($proc.ExitCode -eq 0) {
        throw "Sanitizer probe expected to trap under $Preset but exited 0."
    }
} else {
    if ($proc.ExitCode -ne 0) {
        throw "Sanitizer probe failed under $Preset with exit code $($proc.ExitCode)."
    }
}
Write-Output "SANITIZER_PROBE_VERIFIED"

