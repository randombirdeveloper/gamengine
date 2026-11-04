param(
    [string]$Preset = "ninja-debug",
    [string[]]$Locales = @("tr-TR", "en-US"),
    [string[]]$Resolutions = @("640x360", "1280x720"),
    [string]$OutputPath = "docs/validation/fps_r16_visual_acceptance.json"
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
function Test-SemanticBitmap([byte[]]$bytes, [int]$width, [int]$height) {
    $headerSize = 54
    $hudYStart = [int]($height * 0.70)
    $hudGlyphs = 0
    for ($y = $hudYStart; $y -lt $height; $y += 2) {
        $rowOffset = $headerSize + ($y * $width * 4)
        for ($x = 0; $x -lt $width; $x += 2) {
            $px = $rowOffset + ($x * 4)
            $b = [int]$bytes[$px]
            $g = [int]$bytes[$px + 1]
            $r = [int]$bytes[$px + 2]
            $luma = ($r * 299 + $g * 587 + $b * 114) / 1000
            if ($luma -gt 130) { $hudGlyphs++ }
        }
    }
    $centerColors = [Collections.Generic.HashSet[int]]::new()
    $centerXStart = [int]($width * 0.35)
    $centerXEnd = [int]($width * 0.65)
    $centerYStart = [int]($height * 0.40)
    $centerYEnd = [int]($height * 0.85)
    for ($y = $centerYStart; $y -lt $centerYEnd; $y += 4) {
        $rowOffset = $headerSize + ($y * $width * 4)
        for ($x = $centerXStart; $x -lt $centerXEnd; $x += 4) {
            $px = $rowOffset + ($x * 4)
            $b = [int]$bytes[$px]
            $g = [int]$bytes[$px + 1]
            $r = [int]$bytes[$px + 2]
            $rgb = ($r -shl 16) -bor ($g -shl 8) -bor $b
            $centerColors.Add($rgb) | Out-Null
        }
    }
    return [PSCustomObject]@{
        hudGlyphPixels = $hudGlyphs
        centerUniqueColors = $centerColors.Count
        hasVisibleHud = ($hudGlyphs -ge 20)
        hasDetailedCenter = ($centerColors.Count -ge 8)
    }
}
$images = [Collections.Generic.List[object]]::new()
foreach ($loc in $Locales) {
    foreach ($resolution in $Resolutions) {
        if ($resolution -notmatch '^(\d+)x(\d+)$') { throw "Invalid resolution: $resolution" }
        $width = [int]$Matches[1]
        $height = [int]$Matches[2]
        $hashes = [Collections.Generic.HashSet[string]]::new()
        foreach ($variant in 1..9) {
            $name = "weapon_${loc}_${variant}_${resolution}.bmp"
            $uri = "@user://$relativeRoot/$name"
            $start = [Diagnostics.ProcessStartInfo]::new()
            $start.FileName = $executable
            $start.WorkingDirectory = $workspaceRoot
            $start.Arguments = "--snapshot $uri --width $width --height $height --variant $variant --locale $loc"
            $start.UseShellExecute = $false
            $start.CreateNoWindow = $true
            $start.RedirectStandardError = $true
            $start.RedirectStandardOutput = $true
            $process = [Diagnostics.Process]::new()
            $process.StartInfo = $start
            $err = ""
            $out = ""
            try {
                if (-not $process.Start()) { throw "Snapshot process failed to start." }
                $err = $process.StandardError.ReadToEnd()
                $out = $process.StandardOutput.ReadToEnd()
                if (-not $process.WaitForExit(30000)) {
                    $process.Kill()
                    $process.WaitForExit()
                    throw "Snapshot process timed out."
                }
                if ($process.ExitCode -ne 0) { throw "Snapshot failed for variant $variant at $resolution with exit $($process.ExitCode). Out: $out Err: $err" }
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
            $semantic = Test-SemanticBitmap $bytes $width $height
            if (-not $semantic.hasVisibleHud) {
                throw "Semantic violation: HUD glyphs missing in bottom region for variant $variant ($loc, $resolution)."
            }
            if (-not $semantic.hasDetailedCenter) {
                throw "Semantic violation: viewmodel geometry missing or flat in center region for variant $variant ($loc, $resolution)."
            }
            $images.Add([PSCustomObject]@{
                variant = $variant
                resolution = $resolution
                locale = $loc
                file = $path
                sha256 = $hash
                bytes = $bytes.Length
                hudGlyphPixels = $semantic.hudGlyphPixels
                centerUniqueColors = $semantic.centerUniqueColors
            })
        }
    }
}
$report = [PSCustomObject]@{
    timestampUtc = [DateTimeOffset]::UtcNow.ToString("o")
    preset = $Preset
    locales = $Locales
    buildCommit = (& git -C $workspaceRoot rev-parse HEAD)
    configHashes = @(Get-ChildItem -LiteralPath (Join-Path $workspaceRoot "data/configs") -Filter "fps_*.cfg" | Get-FileHash -Algorithm SHA256 | Select-Object Path, Hash)
    method = "Hidden-window SDL_GPU offscreen rendering, synchronized GPU readback, and VFS BMP export"
    semanticChecks = "HUD text glyph density >= 20 pixels, center weapon color variance >= 8 colors, SHA256 uniqueness per resolution"
    images = $images
}
$destination = [IO.Path]::GetFullPath((Join-Path $workspaceRoot $OutputPath))
New-Item -ItemType Directory -Path (Split-Path -Parent $destination) -Force | Out-Null
[IO.File]::WriteAllText($destination, ($report | ConvertTo-Json -Depth 5 -Compress))
Write-Output "GPU_VISUAL_VALIDATION_PASSED: $($images.Count) images verified; $destination"