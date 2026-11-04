param(
    [Parameter(Mandatory = $true)]
    [string]$ManifestPath,
    [switch]$RequireClosed
)
Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"
$workspaceRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$resolvedManifest = if ([IO.Path]::IsPathRooted($ManifestPath)) {
    [IO.Path]::GetFullPath($ManifestPath)
} else {
    [IO.Path]::GetFullPath((Join-Path $workspaceRoot $ManifestPath))
}
if (-not (Test-Path -LiteralPath $resolvedManifest -PathType Leaf)) { throw "Evidence manifest does not exist: $resolvedManifest" }
$manifest = Get-Content -Raw -LiteralPath $resolvedManifest | ConvertFrom-Json
foreach ($name in @("schemaVersion", "source", "environment", "gates", "artifacts")) {
    if ($null -eq $manifest.PSObject.Properties[$name]) { throw "Missing evidence field: $name" }
}
if ($manifest.schemaVersion -ne 1) { throw "Unsupported evidence schema version: $($manifest.schemaVersion)" }
foreach ($name in @("commit", "worktree", "executable", "scene", "configs", "assets", "shaders")) {
    if ($null -eq $manifest.source.PSObject.Properties[$name]) { throw "Missing source field: $name" }
}
if ($manifest.source.commit -notmatch '^[0-9a-f]{40}$') { throw "Source commit must be a full Git hash." }
if ($manifest.source.worktree.state -notin @("clean", "dirty")) { throw "Worktree state must be clean or dirty." }
if ($manifest.source.worktree.state -eq "dirty" -and [string]::IsNullOrWhiteSpace($manifest.source.worktree.diffSha256)) { throw "Dirty worktree requires a diff hash." }
function Test-HashRecord($record, [string]$label) {
    if ($null -eq $record.path -or $null -eq $record.sha256) { throw "$label requires path and sha256." }
    $path = [IO.Path]::GetFullPath((Join-Path $workspaceRoot ([string]$record.path)))
    if (-not $path.StartsWith($workspaceRoot, [StringComparison]::OrdinalIgnoreCase)) { throw "$label escapes workspace." }
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { throw "$label file is missing: $path" }
    $actual = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($actual -ne ([string]$record.sha256).ToLowerInvariant()) { throw "$label hash mismatch: $path" }
}
Test-HashRecord $manifest.source.executable "Executable"
Test-HashRecord $manifest.source.scene "Scene"
foreach ($group in @("configs", "assets", "shaders")) {
    foreach ($record in $manifest.source.$group) { Test-HashRecord $record "$group artifact" }
}
foreach ($name in @("command", "preset", "compiler", "locale", "resolution", "seed", "route", "startedUtc", "finishedUtc", "wallSeconds", "gpu", "audio")) {
    if ($null -eq $manifest.environment.PSObject.Properties[$name]) { throw "Missing environment field: $name" }
}
$start = [DateTimeOffset]::Parse($manifest.environment.startedUtc)
$finish = [DateTimeOffset]::Parse($manifest.environment.finishedUtc)
if ($finish -lt $start) { throw "Evidence finish precedes start." }
if ([Math]::Abs(($finish - $start).TotalSeconds - [double]$manifest.environment.wallSeconds) -gt 1.0) { throw "Evidence wall duration is inconsistent." }
$open = [Collections.Generic.List[string]]::new()
foreach ($name in @("debug", "release", "sanitizer", "visual", "video", "deviceAudio", "stress", "performance", "package", "parity")) {
    $gate = $manifest.gates.PSObject.Properties[$name]
    if ($null -eq $gate) { throw "Missing evidence gate: $name" }
    if ($gate.Value.status -notin @("closed", "open", "unavailable")) { throw "Invalid gate status: $name" }
    if ($gate.Value.status -ne "closed") { $open.Add($name) }
    if ($gate.Value.status -eq "closed" -and [string]::IsNullOrWhiteSpace($gate.Value.artifact)) { throw "Closed gate requires an artifact: $name" }
}
foreach ($artifact in $manifest.artifacts) { Test-HashRecord $artifact "Evidence" }
if ($RequireClosed -and $open.Count -gt 0) { throw "Required gates remain open: $($open -join ', ')" }
[PSCustomObject]@{
    schemaVersion = $manifest.schemaVersion
    commit = $manifest.source.commit
    status = $(if ($open.Count -eq 0) { "closed" } else { "open" })
    openGates = @($open)
    verifiedArtifacts = @($manifest.artifacts).Count
} | ConvertTo-Json -Depth 4
