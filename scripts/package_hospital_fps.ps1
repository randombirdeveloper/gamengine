param(
    [string]$WorkspaceRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path,
    [string]$Preset = "ninja-debug",
    [string]$OutputDir = ""
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

if ([string]::IsNullOrWhiteSpace($OutputDir)) {
    $OutputDir = Join-Path $WorkspaceRoot "dist\HospitalFPS"
}

$buildDir = Join-Path $WorkspaceRoot "build\$Preset"
$stagingDir = Join-Path $WorkspaceRoot "build\staging_hospital_fps"
$manifestPath = Join-Path $WorkspaceRoot "examples\fps\project.manifest"

if (-not (Test-Path -LiteralPath $manifestPath)) {
    $manifestPath = Join-Path $WorkspaceRoot "project.manifest"
}

if (-not (Test-Path -LiteralPath $manifestPath)) {
    throw "Project manifest not found"
}

$manifestContent = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
if ($manifestContent.SchemaVersion -ne 3) {
    throw "Invalid schema version in project manifest"
}

$moduleName = $manifestContent.GameModule
if ([string]::IsNullOrWhiteSpace($moduleName)) {
    throw "Missing GameModule in manifest"
}

if (Test-Path -LiteralPath $stagingDir) {
    Remove-Item -LiteralPath $stagingDir -Recurse -Force
}
New-Item -ItemType Directory -Path $stagingDir -Force | Out-Null

$ninjaCmd = "ninja"
$localWinget = Join-Path $env:LOCALAPPDATA "Microsoft\WinGet\Packages"
if (Test-Path -LiteralPath $localWinget) {
    $ninjaMatch = Get-ChildItem -Path $localWinget -Filter "ninja.exe" -Recurse -File -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($null -ne $ninjaMatch) {
        $ninjaCmd = $ninjaMatch.FullName
    }
}

& $ninjaCmd -C $buildDir
if ($LASTEXITCODE -ne 0) {
    throw "Ninja build failed with exit code $LASTEXITCODE"
}

$engineAppExe = Join-Path $buildDir "engine_app.exe"
$engineDll = Join-Path $buildDir "engine.dll"
$moduleDll = Join-Path $buildDir "$moduleName.dll"
$sdlDll = Join-Path $buildDir "SDL3.dll"

$requiredFiles = @($engineAppExe, $engineDll, $moduleDll, $sdlDll)
foreach ($req in $requiredFiles) {
    if (-not (Test-Path -LiteralPath $req)) {
        throw "Required binary missing: $req"
    }
}

$targetExe = Join-Path $stagingDir "HospitalFPS.exe"
Copy-Item -LiteralPath $engineAppExe -Destination $targetExe -Force
Copy-Item -LiteralPath $engineDll -Destination (Join-Path $stagingDir "engine.dll") -Force
Copy-Item -LiteralPath $moduleDll -Destination (Join-Path $stagingDir "$moduleName.dll") -Force
Copy-Item -LiteralPath $sdlDll -Destination (Join-Path $stagingDir "SDL3.dll") -Force
Copy-Item -LiteralPath $manifestPath -Destination (Join-Path $stagingDir "project.manifest") -Force

$stagingData = Join-Path $stagingDir "data"
New-Item -ItemType Directory -Path $stagingData -Force | Out-Null

$fpsData = Join-Path $WorkspaceRoot "examples\fps\data"
if (Test-Path -LiteralPath $fpsData) {
    Copy-Item -Path "$fpsData\*" -Destination $stagingData -Recurse -Force
}

$engineData = Join-Path $WorkspaceRoot "data"
if (Test-Path -LiteralPath $engineData) {
    $engineSubdirs = @("shaders", "locales", "configs", "assets", "manifests", "licenses")
    foreach ($sub in $engineSubdirs) {
        $srcSub = Join-Path $engineData $sub
        $dstSub = Join-Path $stagingData $sub
        if (Test-Path -LiteralPath $srcSub) {
            New-Item -ItemType Directory -Path $dstSub -Force | Out-Null
            Copy-Item -Path "$srcSub\*" -Destination $dstSub -Recurse -Force
        }
    }
    $srcScenes = Join-Path $engineData "scenes"
    $dstScenes = Join-Path $stagingData "scenes"
    if (Test-Path -LiteralPath $srcScenes) {
        New-Item -ItemType Directory -Path $dstScenes -Force | Out-Null
        Get-ChildItem -Path $srcScenes -File | Where-Object { $_.Name -notmatch "dungeon" -and $_.Name -ne "editor_autosave.scene" } | ForEach-Object {
            Copy-Item -LiteralPath $_.FullName -Destination $dstScenes -Force
        }
    }
}

$stagingUser = Join-Path $stagingData "user"
New-Item -ItemType Directory -Path $stagingUser -Force | Out-Null

$dungeonArtifacts = @(Get-ChildItem -Path $stagingDir -Filter "*dungeon*" -Recurse -ErrorAction SilentlyContinue)
if ($dungeonArtifacts.Count -gt 0) {
    throw "Isolation violation: Dungeon artifacts found in HospitalFPS staging"
}

$stagingDlls = @(Get-ChildItem -Path $stagingDir -Filter "*.dll" -File)
foreach ($dll in $stagingDlls) {
    $name = $dll.Name.ToLowerInvariant()
    if ($name -ne "engine.dll" -and $name -ne "$($moduleName.ToLowerInvariant()).dll" -and $name -ne "sdl3.dll") {
        throw "Isolation violation: Rogue DLL found in package: $($dll.Name)"
    }
}

$smokeProcess = Start-Process -FilePath $targetExe -ArgumentList @("--frames", "1") -WorkingDirectory $stagingDir -PassThru -Wait -NoNewWindow
if ($smokeProcess.ExitCode -ne 0) {
    throw "Package smoke test failed with exit code $($smokeProcess.ExitCode)"
}

if (Test-Path -LiteralPath $stagingUser) {
    Remove-Item -LiteralPath $stagingUser -Recurse -Force
}
New-Item -ItemType Directory -Path $stagingUser -Force | Out-Null

if (Test-Path -LiteralPath $OutputDir) {
    Remove-Item -LiteralPath $OutputDir -Recurse -Force
}
New-Item -ItemType Directory -Path (Split-Path -Parent $OutputDir) -Force | Out-Null
Move-Item -LiteralPath $stagingDir -Destination $OutputDir -Force

Write-Output "HOSPITAL_FPS_PACKAGING_PASSED: $OutputDir"
