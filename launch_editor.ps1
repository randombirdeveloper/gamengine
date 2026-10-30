$env:PATH = "C:\Program Files\dotnet;" + [System.Environment]::GetEnvironmentVariable('Path', 'Machine') + ';' + [System.Environment]::GetEnvironmentVariable('Path', 'User')
Start-Process -FilePath "$PSScriptRoot\bin\editor\GameEngine.Editor.exe" -WorkingDirectory $PSScriptRoot
