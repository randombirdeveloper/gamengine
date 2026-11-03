param(
    [string]$Preset = "ninja-debug",
    [ValidateSet("en-US", "tr-TR")][string]$Locale = "tr-TR",
    [string[]]$Resolutions = @("640x360", "1280x720", "1920x1080"),
    [string]$OutputPath = "build/fps_visual_validation.json"
)
Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"
$workspaceRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$executable = Join-Path $workspaceRoot "build/$Preset/engine_app.exe"
if (-not (Test-Path -LiteralPath $executable)) { throw "Native executable does not exist: $executable" }
$runId = [Guid]::NewGuid().ToString("N")
$relativeRoot = "visuals/$runId"
$outputRoot = Join-Path $workspaceRoot "data/user/$relativeRoot"
New-Item -ItemType Directory -Path $outputRoot -Force | Out-Null
$images = [Collections.Generic.List[object]]::new()
foreach ($resolution in $Resolutions) {
    if ($resolution -notmatch '^(\d+)x(\d+)$') { throw "Invalid resolution: $resolution" }
    $width = [int]$Matches[1]
    $height = [int]$Matches[2]
    $hashes = [Collections.Generic.HashSet[string]]::new()
    foreach ($variant in 1..8) {
        $name = "weapon_${variant}_${resolution}.bmp"
        $uri = "@user://$relativeRoot/$name"
        $start = [Diagnostics.ProcessStartInfo]::new()
        $start.FileName = $executable
        $start.WorkingDirectory = $workspaceRoot
        $start.Arguments = "--snapshot $uri --width $width --height $height --variant $variant --locale $Locale"
        $start.UseShellExecute = $false
        $start.CreateNoWindow = $true
        $process = [Diagnostics.Process]::new()
        $process.StartInfo = $start
        try {
            if (-not $process.Start()) { throw "Snapshot process failed to start." }
            if (-not $process.WaitForExit(30000)) {
                $process.Kill()
                $process.WaitForExit()
                throw "Snapshot process timed out."
            }
            if ($process.ExitCode -ne 0) { throw "Snapshot failed for variant $variant at $resolution with exit $($process.ExitCode)." }
        } finally { $process.Dispose() }
        $path = Join-Path $outputRoot $name
        [byte[]]$bytes = [IO.File]::ReadAllBytes($path)
        if ($bytes.Length -ne 54 + $width * $height * 4 -or $bytes[0] -ne 0x42 -or $bytes[1] -ne 0x4D -or
            [BitConverter]::ToInt32($bytes,18) -ne $width -or [BitConverter]::ToInt32($bytes,22) -ne -$height -or
            [BitConverter]::ToUInt16($bytes,28) -ne 32) { throw "Invalid GPU snapshot bitmap: $path" }
        $hasher = [Security.Cryptography.SHA256]::Create()
        try { $hash = [BitConverter]::ToString($hasher.ComputeHash($bytes)).Replace("-", "") }
        finally { $hasher.Dispose() }
        if (-not $hashes.Add($hash)) { throw "Two weapon variants produced identical GPU images at $resolution." }
        $images.Add([PSCustomObject]@{ variant = $variant; resolution = $resolution; file = $path; sha256 = $hash; bytes = $bytes.Length })
    }
}
$report = [PSCustomObject]@{
    timestampUtc = [DateTimeOffset]::UtcNow.ToString("o")
    preset = $Preset
    locale = $Locale
    buildCommit = (& git -C $workspaceRoot rev-parse HEAD)
    configHashes = @(Get-ChildItem -LiteralPath (Join-Path $workspaceRoot "data/configs") -Filter "fps_*.cfg" | Get-FileHash -Algorithm SHA256 | Select-Object Path, Hash)
    method = "Hidden-window SDL_GPU offscreen rendering, synchronized GPU readback, and VFS BMP export"
    images = $images
}
$destination = [IO.Path]::GetFullPath((Join-Path $workspaceRoot $OutputPath))
New-Item -ItemType Directory -Path (Split-Path -Parent $destination) -Force | Out-Null
[IO.File]::WriteAllText($destination, ($report | ConvertTo-Json -Depth 5))
Write-Output "GPU_VISUAL_VALIDATION_PASSED: $($images.Count) images; $destination"
