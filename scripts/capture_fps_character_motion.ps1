param(
    [string]$Preset = "ninja-debug",
    [string]$Locale = "tr-TR",
    [ValidateSet("walk", "attack", "hit", "death", "crawler")][string]$ProfileName,
    [ValidateRange(1,10000)][int[]]$FrameTicks
)
Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"
$workspace = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$executable = Join-Path $workspace "build/$Preset/engine_app.exe"
$scenarioPath = Join-Path $workspace "data/configs/fps_scenario_crawler.cfg"
$nativeRoot = Join-Path $workspace "data/user/fps_r06_motion"
$imageRoot = Join-Path $workspace "docs/screenshots/fps_r06_motion"
$evidenceRoot = Join-Path $workspace "docs/validation/fps_r06_motion"
foreach ($directory in @($nativeRoot, $imageRoot, $evidenceRoot)) {
    New-Item -ItemType Directory -Force -Path $directory | Out-Null
}
$original = [IO.File]::ReadAllBytes($scenarioPath)
$utf8 = [Text.UTF8Encoding]::new($false)
function Skip-GifBlocks([byte[]]$Bytes, [int]$Offset) {
    while ($Offset -lt $Bytes.Length) {
        $length = [int]$Bytes[$Offset]
        $Offset += 1
        if ($length -eq 0) { return $Offset }
        if ($length -gt $Bytes.Length - $Offset) { throw "Truncated GIF data block." }
        $Offset += $length
    }
    throw "Unterminated GIF data block."
}
function Set-GifTiming([string]$Path, [int[]]$Steps) {
    [byte[]]$bytes = [IO.File]::ReadAllBytes($Path)
    if ($bytes.Length -lt 13 -or [Text.Encoding]::ASCII.GetString($bytes,0,3) -ne "GIF") { throw "Invalid GIF header." }
    $offset = 13
    if (($bytes[10] -band 128) -ne 0) { $offset += [int](3 * [Math]::Pow(2, ($bytes[10] -band 7) + 1)) }
    if ($offset -gt $bytes.Length) { throw "Truncated GIF color table." }
    $output = [IO.MemoryStream]::new()
    $frames = 0
    $transparent = [byte]0
    $flags = [byte]8
    try {
        $output.Write($utf8.GetBytes("GIF89a"),0,6)
        $output.Write($bytes,6,$offset - 6)
        [byte[]]$loop = @(33,255,11) + [Text.Encoding]::ASCII.GetBytes("NETSCAPE2.0") + @(3,1,0,0,0)
        $output.Write($loop,0,$loop.Length)
        while ($offset -lt $bytes.Length) {
            $start = $offset
            if ($bytes[$offset] -eq 59) { $output.WriteByte(59); break }
            if ($bytes[$offset] -eq 33) {
                if ($offset + 2 -ge $bytes.Length) { throw "Truncated GIF extension." }
                $offset = Skip-GifBlocks $bytes ($offset + 2)
                if ($bytes[$start + 1] -eq 249) {
                    if ($offset - $start -ne 8 -or $bytes[$start + 2] -ne 4) { throw "Invalid GIF control extension." }
                    $flags = [byte](8 -bor ($bytes[$start + 3] -band 1))
                    $transparent = $bytes[$start + 6]
                } else { $output.Write($bytes,$start,$offset - $start) }
                continue
            }
            if ($bytes[$offset] -ne 44 -or $offset + 10 -gt $bytes.Length -or $frames -ge $Steps.Length) { throw "Invalid GIF image descriptor." }
            $gap = if ($frames + 1 -lt $Steps.Length) { $Steps[$frames + 1] - $Steps[$frames] } else { 12 }
            $delay = [int][Math]::Max(1,[Math]::Round($gap * 100 / 60))
            [byte[]]$control = @(33,249,4,$flags,($delay -band 255),(($delay -shr 8) -band 255),$transparent,0)
            $output.Write($control,0,$control.Length)
            $offset += 10
            if (($bytes[$start + 9] -band 128) -ne 0) { $offset += [int](3 * [Math]::Pow(2, ($bytes[$start + 9] -band 7) + 1)) }
            if ($offset -ge $bytes.Length) { throw "Truncated GIF image data." }
            $offset = Skip-GifBlocks $bytes ($offset + 1)
            $output.Write($bytes,$start,$offset - $start)
            $flags = [byte]8
            $transparent = [byte]0
            $frames += 1
        }
        if ($frames -ne $Steps.Length) { throw "GIF timing frame count mismatch." }
        [IO.File]::WriteAllBytes($Path,$output.ToArray())
    } finally { $output.Dispose() }
}
$profiles = @(
    @{ Name = "walk"; Target = "(-1.5, 0.0, -22.0, 500.0)"; Kind = 0; Pitch = "10.0"; Fire = 0; Training = "false"; Ticks = @(1,5,9,13,17,21,25,29) },
    @{ Name = "attack"; Target = "(-0.6, 0.0, -24.5, 500.0)"; Kind = 0; Pitch = "0.0"; Fire = 0; Training = "false"; Ticks = @(1,5,9,13,17,21,25,29,33,37,41,45) },
    @{ Name = "hit"; Target = "(0.0, 0.0, -21.0, 500.0)"; Kind = 0; Pitch = "10.0"; Fire = 1; Training = "true"; Ticks = @(1,3,5,7,9,11,13,15,17,19) },
    @{ Name = "death"; Target = "(0.0, 0.0, -21.0, 1.0)"; Kind = 0; Pitch = "15.0"; Fire = 1; Training = "true"; Ticks = @(1,7,13,19,25,31,37,43,49,55,61,67) },
    @{ Name = "crawler"; Target = "(-2.5, 0.0, -22.0, 500.0)"; Kind = 1; Pitch = "15.0"; Fire = 0; Training = "false"; Ticks = @(1,5,9,13,17,21,25,29) }
)
if ($ProfileName) { $profiles = @($profiles | Where-Object { $_.Name -eq $ProfileName }) }
if ($FrameTicks) { foreach ($profile in $profiles) { $profile.Ticks = $FrameTicks } }
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName PresentationCore
Add-Type -AssemblyName WindowsBase
try {
    foreach ($profile in $profiles) {
        $records = [Collections.Generic.List[object]]::new()
        foreach ($tick in $profile.Ticks) {
            $config = "[fps.scenario]`npose = (0.0, 0.0, -26.0, 0.0)`ntarget = $($profile.Target)`ntiming = (0.016666667, $tick.0, $($profile.Fire).0, 0.0)`nactions = (2.0, 0.0, 0.0, 0.0)`nmonster_kind = $($profile.Kind)`nlook_pitch_degrees = $($profile.Pitch)`ntraining_target = $($profile.Training)`n"
            [IO.File]::WriteAllText($scenarioPath, $config, $utf8)
            $name = "{0}_{1:D4}" -f $profile.Name, $tick
            $start = [Diagnostics.ProcessStartInfo]::new()
            $start.FileName = $executable
            $start.WorkingDirectory = $workspace
            $start.Arguments = "--snapshot @user://fps_r06_motion/$name.bmp --width 960 --height 540 --variant 9 --locale $Locale"
            $start.UseShellExecute = $false
            $start.CreateNoWindow = $true
            $process = [Diagnostics.Process]::new()
            $process.StartInfo = $start
            try {
                if (-not $process.Start()) { throw "Native capture did not start." }
                if (-not $process.WaitForExit(30000)) {
                    $process.Kill()
                    $process.WaitForExit()
                    throw "Native capture timed out: $name"
                }
                if ($process.ExitCode -ne 0) { throw "Native capture failed: $name, exit $($process.ExitCode)" }
            } finally { $process.Dispose() }
            $bitmap = [Drawing.Image]::FromFile((Join-Path $nativeRoot "$name.bmp"))
            $png = Join-Path $imageRoot "$name.png"
            try { $bitmap.Save($png, [Drawing.Imaging.ImageFormat]::Png) } finally { $bitmap.Dispose() }
            $configHash = [Security.Cryptography.SHA256]::Create()
            try { $hash = [BitConverter]::ToString($configHash.ComputeHash($utf8.GetBytes($config))).Replace("-", "") } finally { $configHash.Dispose() }
            $records.Add([ordered]@{ step = $tick; config = $config; config_sha256 = $hash; frame = "$name.png"; frame_sha256 = (Get-FileHash -LiteralPath $png -Algorithm SHA256).Hash })
            Write-Output "CAPTURE $name"
        }
        $encoder = [Windows.Media.Imaging.GifBitmapEncoder]::new()
        for ($index = 0; $index -lt $records.Count; $index++) {
            $path = Join-Path $imageRoot $records[$index].frame
            $source = [Windows.Media.Imaging.BitmapFrame]::Create([Uri]$path, [Windows.Media.Imaging.BitmapCreateOptions]::PreservePixelFormat, [Windows.Media.Imaging.BitmapCacheOption]::OnLoad)
            $metadata = [Windows.Media.Imaging.BitmapMetadata]::new("gif")
            $gap = if ($index + 1 -lt $records.Count) { $records[$index + 1].step - $records[$index].step } else { 12 }
            $metadata.SetQuery("/grctlext/Delay", [uint16][Math]::Max(1, [Math]::Round($gap * 100 / 60)))
            $metadata.SetQuery("/grctlext/Disposal", [byte]2)
            if ($index -eq 0) {
                $metadata.SetQuery("/appext/Application", [Text.Encoding]::ASCII.GetBytes("NETSCAPE2.0"))
                $metadata.SetQuery("/appext/Data", [byte[]](3,1,0,0,0))
            }
            $frame = [Windows.Media.Imaging.BitmapFrame]::Create($source, $null, $metadata, $null)
            $encoder.Frames.Add($frame)
        }
        $gifPath = Join-Path $imageRoot "$($profile.Name).gif"
        $stream = [IO.File]::Open($gifPath, [IO.FileMode]::Create, [IO.FileAccess]::Write)
        try { $encoder.Save($stream) } finally { $stream.Dispose() }
        Set-GifTiming $gifPath $profile.Ticks
        $stream = [IO.File]::OpenRead($gifPath)
        try {
            $decoder = [Windows.Media.Imaging.GifBitmapDecoder]::new($stream, [Windows.Media.Imaging.BitmapCreateOptions]::PreservePixelFormat, [Windows.Media.Imaging.BitmapCacheOption]::OnLoad)
            if ($decoder.Frames.Count -ne $records.Count) { throw "Encoded motion frame count mismatch." }
            if ($decoder.Frames[0].Metadata.GetQuery("/grctlext/Delay") -le 0) { throw "Encoded motion timing was lost." }
        } finally { $stream.Dispose() }
        $evidence = [ordered]@{ profile = $profile.Name; locale = $Locale; capture = "scripted fixed-step native GPU snapshots"; normal_runtime_video = $false; capture_tool_sha256 = (Get-FileHash -LiteralPath $PSCommandPath -Algorithm SHA256).Hash; gif_sha256 = (Get-FileHash -LiteralPath $gifPath -Algorithm SHA256).Hash; frames = $records.ToArray() }
        [IO.File]::WriteAllText((Join-Path $evidenceRoot "$($profile.Name).json"), ($evidence | ConvertTo-Json -Depth 8) + "`n", $utf8)
    }
} finally { [IO.File]::WriteAllBytes($scenarioPath, $original) }
$catalogs = [Collections.Generic.List[object]]::new()
foreach ($domain in @("assets/models", "assets/animations", "assets/fonts", "configs", "shaders")) {
    $root = Join-Path $workspace "data/$domain"
    $entries = [ordered]@{}
    if (Test-Path -LiteralPath $root) {
        foreach ($file in (Get-ChildItem -LiteralPath $root -File -Recurse | Sort-Object FullName)) {
            $relative = $file.FullName.Substring($workspace.Length + 1).Replace("\", "/")
            $entries[$relative] = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash
        }
    }
    if ($entries.Count -gt 236) { throw "Evidence catalog needs partitioning: $domain" }
    $name = $domain.Replace("/", "_") + ".json"
    $path = Join-Path $evidenceRoot $name
    [IO.File]::WriteAllText($path, ($entries | ConvertTo-Json -Depth 3) + "`n", $utf8)
    $catalogs.Add([ordered]@{ file = $name; sha256 = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash })
}
$sourceDiff = [string]::Join("`n", @(& git -C $workspace diff --binary HEAD -- src data cmake CMakeLists.txt))
$hasher = [Security.Cryptography.SHA256]::Create()
try { $sourceDiffHash = [BitConverter]::ToString($hasher.ComputeHash($utf8.GetBytes($sourceDiff))).Replace("-", "") } finally { $hasher.Dispose() }
$manifest = [ordered]@{
    commit = (git -C $workspace rev-parse HEAD).Trim()
    executable_sha256 = (Get-FileHash -LiteralPath $executable -Algorithm SHA256).Hash
    skeletal_provenance_sha256 = (Get-FileHash -LiteralPath (Join-Path $workspace "data/manifests/fps_skeletal_provenance.json") -Algorithm SHA256).Hash
    scene_sha256 = (Get-FileHash -LiteralPath (Join-Path $workspace "data/scenes/fps_shooter_polygon.scene") -Algorithm SHA256).Hash
    animation_settings_sha256 = (Get-FileHash -LiteralPath (Join-Path $workspace "data/configs/fps_animation.cfg") -Algorithm SHA256).Hash
    selected_adapter_reported = $false
    capture_tool_sha256 = (Get-FileHash -LiteralPath $PSCommandPath -Algorithm SHA256).Hash
    source_diff_utf8_sha256 = $sourceDiffHash
    source_clean = ($sourceDiff.Length -eq 0)
    catalogs = $catalogs.ToArray()
    profiles = @($profiles | ForEach-Object { $_.Name })
}
[IO.File]::WriteAllText((Join-Path $evidenceRoot "manifest.json"), ($manifest | ConvertTo-Json -Depth 4) + "`n", $utf8)
Write-Output "CHARACTER_MOTION_CAPTURE_COMPLETE"
