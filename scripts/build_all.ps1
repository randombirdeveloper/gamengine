param(
    [string]$Preset = "ninja-debug"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$workspaceRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$buildDir = Join-Path $workspaceRoot "build\$Preset"

if (-not (Test-Path -LiteralPath $buildDir)) {
    cmake --preset $Preset
}

ninja -C $buildDir
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

ctest --test-dir $buildDir --output-on-failure
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

$dotnetConfig = if ($Preset -like "*release*") { "Release" } else { "Debug" }
$editorProj = Join-Path $workspaceRoot "editor\GameEngine.Editor.csproj"
dotnet build $editorProj -c $dotnetConfig "-p:EngineBuildDir=$buildDir"
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

Write-Output "BUILD_ALL_SUCCESS"
exit 0
