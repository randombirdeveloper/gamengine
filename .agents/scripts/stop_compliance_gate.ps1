Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$stdinPayload = [Console]::In.ReadToEnd()
if (-not [string]::IsNullOrWhiteSpace($stdinPayload)) {
    try {
        $hookInput = $stdinPayload | ConvertFrom-Json
        if ($null -ne $hookInput.PSObject.Properties['terminationReason']) {
            if ($hookInput.terminationReason -ne 'NO_TOOL_CALL') {
                Write-Output (@{ decision = 'allow' } | ConvertTo-Json -Compress)
                exit 0
            }
        }
    } catch {
        Write-Output (@{ decision = 'allow' } | ConvertTo-Json -Compress)
        exit 0
    }
}

$workspaceRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$auditorScript = Join-Path $workspaceRoot '.agents\skills\rule-compliance-auditor\scripts\verify_compliance.ps1'

if (-not (Test-Path -LiteralPath $auditorScript)) {
    $missingMsg = @{
        decision = 'continue'
        reason   = 'CRITICAL GATE BREACH: verify_compliance.ps1 is missing. Restore compliance verifier immediately.'
    }
    Write-Output ($missingMsg | ConvertTo-Json -Compress)
    exit 0
}

$auditJsonRaw = & powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass -File $auditorScript -WorkspaceRoot $workspaceRoot -JsonSummaryOnly
$auditExit = $LASTEXITCODE

if ($auditExit -ne 0) {
    $auditData = $auditJsonRaw | ConvertFrom-Json
    $formattedItems = @()
    foreach ($item in $auditData.violations) {
        $formattedItems += "[$($item.checkId)] $($item.file):$($item.line) ($($item.detail))"
    }
    $joinedSummary = $formattedItems -join '; '

    $blockResponse = @{
        decision = 'continue'
        reason   = "MANDATORY ENGINE RULE VIOLATION ($($auditData.violationCount) total): $joinedSummary. Fix all violations and re-run verify_compliance.ps1 before finishing."
    }
    Write-Output ($blockResponse | ConvertTo-Json -Compress)
    exit 0
}

$gitDir = Join-Path $workspaceRoot '.git'
$gitCmd = Get-Command git -ErrorAction SilentlyContinue
if ($null -ne $gitCmd) {
    if (-not (Test-Path -LiteralPath $gitDir)) {
        $noGitMsg = @{
            decision = 'continue'
            reason   = 'MANDATORY AUTO-COMMIT RULE (AGENT.md Section 8): Git repository is not initialized. Initialize git and create an atomic commit of verified changes before finishing.'
        }
        Write-Output ($noGitMsg | ConvertTo-Json -Compress)
        exit 0
    }

    $dirtyLines = @(& git -C $workspaceRoot status --porcelain)
    if ($dirtyLines.Count -gt 0) {
        $dirtyMsg = @{
            decision = 'continue'
            reason   = "MANDATORY AUTO-COMMIT RULE (AGENT.md Section 8): Working tree has $($dirtyLines.Count) uncommitted file change(s). Stage and create an atomic Conventional Git Commit after verification before ending your turn."
        }
        Write-Output ($dirtyMsg | ConvertTo-Json -Compress)
        exit 0
    }
}

Write-Output (@{ decision = 'allow' } | ConvertTo-Json -Compress)
exit 0
