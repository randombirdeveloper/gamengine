param(
    [string]$WorkspaceRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..\..\..")).Path,
    [switch]$JsonSummaryOnly
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$MaxFileLines = 300
$MaxMainLines = 30
$ExcludedDirs = @('.git', 'build', 'out', '.cache', 'node_modules', 'bin', 'obj', 'dist')
$TextExtensions = @(
    '.c', '.h', '.cs', '.xaml', '.md', '.cmake', '.json', '.ps1', '.py',
    '.cfg', '.loc', '.manifest', '.scene', '.glsl', '.hlsl'
)
$AllowedSdl3Prefixes = @(
    'src\platform\backend_sdl3\',
    'src\renderer\backend_sdl_gpu\',
    'src\audio\backend_sdl3\',
    'src\vfs\backend_sdl3_storage\',
    'tests\platform\backend_sdl3\',
    'tests\renderer\backend_sdl_gpu\',
    'tests\audio\backend_sdl3\',
    'tests\vfs\backend_sdl3_storage\'
)

$Violations = [System.Collections.Generic.List[object]]::new()

function Add-Violation {
    param([string]$CheckId, [string]$RelPath, [int]$Line, [string]$Detail)
    $Violations.Add([PSCustomObject]@{
        checkId = $CheckId
        file    = $RelPath
        line    = $Line
        detail  = $Detail
    })
}

function Test-ExcludedPath {
    param([string]$RelPath)
    $segments = $RelPath -split '[\\/]'
    foreach ($seg in $segments) {
        if ($ExcludedDirs -contains $seg) {
            return $true
        }
    }
    return $false
}

function Test-CStyleComments {
    param([string]$RawText, [string]$RelPath)
    $len = $RawText.Length
    $idx = 0
    $lineNum = 1
    $inStr = $false
    $inChr = $false
    while ($idx -lt $len) {
        $ch = $RawText[$idx]
        if ($ch -eq "`n") {
            $lineNum++
            $inStr = $false
            $inChr = $false
            $idx++
            continue
        }
        if ($inStr) {
            if ($ch -eq '\' -and ($idx + 1) -lt $len) {
                $idx += 2
                continue
            }
            if ($ch -eq '"') { $inStr = $false }
            $idx++
            continue
        }
        if ($inChr) {
            if ($ch -eq '\' -and ($idx + 1) -lt $len) {
                $idx += 2
                continue
            }
            if ($ch -eq "'") { $inChr = $false }
            $idx++
            continue
        }
        if ($ch -eq '"') { $inStr = $true; $idx++; continue }
        if ($ch -eq "'") { $inChr = $true; $idx++; continue }
        if ($ch -eq '/' -and ($idx + 1) -lt $len) {
            $next = $RawText[$idx + 1]
            if ($next -eq '/' -or $next -eq '*') {
                Add-Violation -CheckId 'CHK-NOCOMMENT' -RelPath $RelPath -Line $lineNum -Detail 'C/shader comment token prohibited'
                return
            }
        }
        $idx++
    }
}

function Test-HashScriptComments {
    param([string[]]$Lines, [string]$RelPath)
    for ($lineIdx = 0; $lineIdx -lt $Lines.Count; $lineIdx++) {
        $lineText = $Lines[$lineIdx]
        $inDouble = $false
        $inSingle = $false
        for ($pos = 0; $pos -lt $lineText.Length; $pos++) {
            $ch = $lineText[$pos]
            if ($inDouble) {
                if (($ch -eq '`' -or $ch -eq '\') -and ($pos + 1) -lt $lineText.Length) {
                    $pos++
                    continue
                }
                if ($ch -eq '"') { $inDouble = $false }
                continue
            }
            if ($inSingle) {
                if ($ch -eq "'") { $inSingle = $false }
                continue
            }
            if ($ch -eq '"') { $inDouble = $true; continue }
            if ($ch -eq "'") { $inSingle = $true; continue }
            if ($ch -eq '#') {
                Add-Violation -CheckId 'CHK-NOCOMMENT' -RelPath $RelPath -Line ($lineIdx + 1) -Detail 'Script hash comment prohibited'
                return
            }
        }
    }
}

$rootFull = (Resolve-Path -LiteralPath $WorkspaceRoot).Path.TrimEnd('\', '/')
$allFiles = Get-ChildItem -LiteralPath $rootFull -Recurse -File -Force

foreach ($file in $allFiles) {
    $relPath = $file.FullName.Substring($rootFull.Length + 1)
    if (Test-ExcludedPath -RelPath $relPath) { continue }

    $ext = $file.Extension.ToLowerInvariant()
    $isCmakeLists = ($file.Name -ieq 'CMakeLists.txt')
    if (-not $isCmakeLists -and ($TextExtensions -notcontains $ext)) { continue }

    $lines = [System.IO.File]::ReadAllLines($file.FullName)
    $rawText = [System.IO.File]::ReadAllText($file.FullName)

    if ($lines.Count -gt $MaxFileLines) {
        Add-Violation -CheckId 'CHK-LINES' -RelPath $relPath -Line $lines.Count -Detail "File has $($lines.Count) lines (max $MaxFileLines)"
    }
    if ($relPath -ieq 'src\main.c' -and $lines.Count -gt $MaxMainLines) {
        Add-Violation -CheckId 'CHK-MAINCAP' -RelPath $relPath -Line $lines.Count -Detail "src/main.c exceeds $MaxMainLines lines"
    }

    if (@('.c', '.h', '.cs', '.glsl', '.hlsl') -contains $ext) {
        Test-CStyleComments -RawText $rawText -RelPath $relPath
    }
    if ($isCmakeLists -or @('.cmake', '.ps1', '.py') -contains $ext) {
        Test-HashScriptComments -Lines $lines -RelPath $relPath
    }
    if (@('.md', '.xaml') -contains $ext) {
        $htmlCommentToken = '<' + '!--'
        for ($mIdx = 0; $mIdx -lt $lines.Count; $mIdx++) {
            if ($lines[$mIdx].Contains($htmlCommentToken)) {
                Add-Violation -CheckId 'CHK-NOCOMMENT' -RelPath $relPath -Line ($mIdx + 1) -Detail 'HTML/XML comment prohibited'
                break
            }
        }
    }

    $srcRootPrefix = $null
    $testRootDir = $null
    if ($relPath.StartsWith('src\', [System.StringComparison]::OrdinalIgnoreCase)) {
        $srcRootPrefix = 'src\'
        $testRootDir = Join-Path $rootFull 'tests'
    } elseif ($relPath.StartsWith('examples\fps\src\', [System.StringComparison]::OrdinalIgnoreCase)) {
        $srcRootPrefix = 'examples\fps\src\'
        $testRootDir = Join-Path $rootFull 'examples\fps\tests'
    } elseif ($relPath.StartsWith('examples\dungeon\src\', [System.StringComparison]::OrdinalIgnoreCase)) {
        $srcRootPrefix = 'examples\dungeon\src\'
        $testRootDir = Join-Path $rootFull 'examples\dungeon\tests'
    }

    $isUnderSrc = ($null -ne $srcRootPrefix)
    $isUnderTests = $relPath.StartsWith('tests\', [System.StringComparison]::OrdinalIgnoreCase) -or
                    $relPath.StartsWith('examples\fps\tests\', [System.StringComparison]::OrdinalIgnoreCase) -or
                    $relPath.StartsWith('examples\dungeon\tests\', [System.StringComparison]::OrdinalIgnoreCase)

    if ($isUnderSrc -and $ext -eq '.c' -and ($file.Name -ine 'main.c')) {
        $expectedHeader = [System.IO.Path]::ChangeExtension($file.FullName, '.h')
        if (-not (Test-Path -LiteralPath $expectedHeader)) {
            Add-Violation -CheckId 'CHK-PAIRING' -RelPath $relPath -Line 1 -Detail 'Missing matching .h file for .c module'
        }
        $relDirFromSrc = [System.IO.Path]::GetDirectoryName($relPath.Substring($srcRootPrefix.Length))
        $testDir = if ([string]::IsNullOrEmpty($relDirFromSrc)) { $testRootDir } else { Join-Path $testRootDir $relDirFromSrc }
        $exactTest = Join-Path $testDir ("test_$($file.BaseName).c")
        $splitPattern = "test_$($file.BaseName)_*.c"
        $hasSplitTests = (Test-Path -LiteralPath $testDir) -and (@(Get-ChildItem -LiteralPath $testDir -Filter $splitPattern -File).Count -gt 0)
        if ((-not (Test-Path -LiteralPath $exactTest)) -and (-not $hasSplitTests)) {
            Add-Violation -CheckId 'CHK-TEST-MIRROR' -RelPath $relPath -Line 1 -Detail "Missing unit test suite tests/.../test_$($file.BaseName).c"
        }
    }

    if ($isUnderTests -and $ext -eq '.c' -and ($file.Name -inotmatch '^test_.*main\.c$')) {
        $expectedTestHeader = [System.IO.Path]::ChangeExtension($file.FullName, '.h')
        if (-not (Test-Path -LiteralPath $expectedTestHeader)) {
            Add-Violation -CheckId 'CHK-PAIRING' -RelPath $relPath -Line 1 -Detail 'Missing matching .h file for test .c module'
        }
    }

    if ($isUnderSrc -and $ext -eq '.h') {
        $base = $file.BaseName
        $isDeclOnly = $base.EndsWith('_defs') -or $base.EndsWith('_types') -or ($base -ieq 'compiler_attributes')
        if (-not $isDeclOnly) {
            $expectedSource = [System.IO.Path]::ChangeExtension($file.FullName, '.c')
            if (-not (Test-Path -LiteralPath $expectedSource)) {
                Add-Violation -CheckId 'CHK-PAIRING' -RelPath $relPath -Line 1 -Detail 'Header requires matching .c file or _defs.h/_types.h suffix'
            }
        }
    }

    if (($isUnderSrc -or $isUnderTests) -and (@('.c', '.h') -contains $ext)) {
        for ($cIdx = 0; $cIdx -lt $lines.Count; $cIdx++) {
            $ln = $lines[$cIdx]
            if ($ln -match '#\s*include\s*[<"]SDL2/') {
                Add-Violation -CheckId 'CHK-SDL-LEAK' -RelPath $relPath -Line ($cIdx + 1) -Detail 'Legacy SDL2 header prohibited; use isolated SDL3 backends'
            }
            if ($ln -match '#\s*include\s*[<"]SDL3/') {
                $allowedSdl = $false
                foreach ($prefix in $AllowedSdl3Prefixes) {
                    if ($relPath.StartsWith($prefix, [System.StringComparison]::OrdinalIgnoreCase)) { $allowedSdl = $true; break }
                }
                if (-not $allowedSdl) {
                    Add-Violation -CheckId 'CHK-SDL-LEAK' -RelPath $relPath -Line ($cIdx + 1) -Detail 'SDL3 include leaked outside isolated backend folders'
                }
            }
            if ($isUnderSrc) {
                if ($ln -match '\b(strcpy|strncpy|strcat|strncat|sprintf|vsprintf|gets|scanf|sscanf|strtok|atoi|atol|atof|rand|srand|exit|_Exit|abort|alloca|setjmp|longjmp)\s*\(') {
                    Add-Violation -CheckId 'CHK-BANNED-API' -RelPath $relPath -Line ($cIdx + 1) -Detail 'Banned unsafe CRT or termination function call'
                }
                if (($relPath -ine 'src\memory\os_memory_backend.c') -and ($ln -match '\b(malloc|calloc|realloc|free|_aligned_malloc|aligned_alloc)\s*\(')) {
                    Add-Violation -CheckId 'CHK-BANNED-API' -RelPath $relPath -Line ($cIdx + 1) -Detail 'Raw heap call outside src/memory/os_memory_backend.c'
                }
            }
            if ($isUnderSrc -and $ext -eq '.c') {
                if ($ln -match '^\s*static\s+(?!const\b)(?!inline\b)[A-Za-z_][A-Za-z0-9_\s\*]*\s+[A-Za-z_][A-Za-z0-9_]*\s*(=|;|\[)') {
                    Add-Violation -CheckId 'CHK-GLOBAL' -RelPath $relPath -Line ($cIdx + 1) -Detail 'Mutable static variable prohibited; store state in context struct'
                }
                if ($ln -match '^\s*#\s*define\b') {
                    Add-Violation -CheckId 'CHK-MAGIC' -RelPath $relPath -Line ($cIdx + 1) -Detail '#define inside .c prohibited; move to *_defs.h'
                }
                if ($ln -notmatch '^\s*#\s*include\b') {
                    if ($ln -match '"[^"]*"' -or $ln -match "'[^']*'") {
                        Add-Violation -CheckId 'CHK-MAGIC' -RelPath $relPath -Line ($cIdx + 1) -Detail 'Inline string/char literal in .c prohibited; use *_defs.h macro'
                    }
                    $scrubbed = $ln -replace '=\s*\{\s*0\s*\}', ''
                    $scrubbed = $scrubbed -replace '[A-Za-z_][A-Za-z0-9_]*', ''
                    if ($scrubbed -match '(0x[0-9A-Fa-f]+|\d+(\.\d+)?)') {
                        Add-Violation -CheckId 'CHK-MAGIC' -RelPath $relPath -Line ($cIdx + 1) -Detail 'Magic numeric literal in .c prohibited; use *_defs.h macro'
                    }
                }
            }
        }
    }
}

if ($JsonSummaryOnly) {
    $resultObj = @{
        compliant      = ($Violations.Count -eq 0)
        violationCount = $Violations.Count
        violations     = @($Violations | Select-Object -First 15)
    }
    Write-Output ($resultObj | ConvertTo-Json -Compress -Depth 4)
    if ($Violations.Count -gt 0) { exit 1 } else { exit 0 }
}

if ($Violations.Count -eq 0) {
    Write-Output 'COMPLIANCE_AUDIT_PASSED: 0 violations detected across workspace.'
    exit 0
}

Write-Output "COMPLIANCE_AUDIT_FAILED: $($Violations.Count) violation(s) detected:"
foreach ($v in $Violations) {
    Write-Output "  [$($v.checkId)] $($v.file):$($v.line) -> $($v.detail)"
}
exit 1
