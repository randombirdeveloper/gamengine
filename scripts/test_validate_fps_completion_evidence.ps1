Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"
$workspaceRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$validator = Join-Path $PSScriptRoot "validate_fps_completion_evidence.ps1"
$valid = Join-Path $workspaceRoot "docs/validation/fps_completion_evidence.json"
$invalid = Join-Path $workspaceRoot "docs/validation/fixtures/fps_completion_evidence_invalid.json"
& $validator -ManifestPath $valid | Out-Null
$failed = $false
try { & $validator -ManifestPath $invalid -ErrorAction Stop | Out-Null }
catch { $failed = $true }
if (-not $failed) { throw "Invalid historical closure fixture was accepted." }
$failed = $false
try { & $validator -ManifestPath $valid -RequireClosed -ErrorAction Stop | Out-Null }
catch { $failed = $true }
if (-not $failed) { throw "Open evidence was accepted as closed." }
Write-Output "FPS_COMPLETION_EVIDENCE_TEST_PASSED"
