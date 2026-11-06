param(
    [string]$WorkspaceRoot = (Get-Location).Path
)

$checks = @(
    @{
        Root = "examples/fps"
        Pattern = "dungeon_"
    },
    @{
        Root = "examples/dungeon"
        Pattern = "fps_"
    },
    @{
        Root = "src"
        Pattern = "fps_"
    },
    @{
        Root = "src"
        Pattern = "dungeon_"
    },
    @{
        Root = "tests"
        Pattern = "fps_"
    },
    @{
        Root = "tests"
        Pattern = "dungeon_"
    }
)

$violations = @()
foreach ($check in $checks) {
    $root = Join-Path $WorkspaceRoot $check.Root
    if (-not (Test-Path -LiteralPath $root)) {
        $violations += "missing:$($check.Root)"
        continue
    }
    $files = Get-ChildItem -LiteralPath $root -Recurse -File | Where-Object {
        $_.Extension -in @(".c", ".h", ".cmake") -or $_.Name -eq "CMakeLists.txt"
    }
    foreach ($file in $files) {
        $matches = Select-String -LiteralPath $file.FullName -Pattern $check.Pattern -SimpleMatch
        foreach ($match in $matches) {
            $relative = $file.FullName.Substring($WorkspaceRoot.Length).TrimStart([char[]]@('\', '/'))
            $violations += "$relative`:$($match.LineNumber):$($check.Pattern)"
        }
    }
}

if ($violations.Count -ne 0) {
    $violations | ForEach-Object { Write-Error $_ }
    exit 1
}

Write-Output "EXAMPLE_ISOLATION_PASSED"
exit 0
