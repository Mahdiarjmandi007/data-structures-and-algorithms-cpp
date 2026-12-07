param(
    [string]$Root = "",
    [string]$StatusFile = "",
    [string]$LogDir = ""
)

$ErrorActionPreference = "Continue"

if ([string]::IsNullOrWhiteSpace($Root)) {
    $Root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
}
if ([string]::IsNullOrWhiteSpace($StatusFile)) {
    $StatusFile = Join-Path $Root "Launcher\build\status.txt"
}
if ([string]::IsNullOrWhiteSpace($LogDir)) {
    $LogDir = Join-Path $Root "Launcher\build\logs"
}

$Root = [System.IO.Path]::GetFullPath($Root)
$StatusFile = [System.IO.Path]::GetFullPath($StatusFile)
$LogDir = [System.IO.Path]::GetFullPath($LogDir)
$Manifest = Join-Path $Root "Launcher\programs.txt"

New-Item -ItemType Directory -Force -Path (Split-Path $StatusFile) | Out-Null
New-Item -ItemType Directory -Force -Path $LogDir | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $Root "Launcher\build\cli") | Out-Null

$Utf8 = New-Object System.Text.UTF8Encoding($false)
[System.IO.File]::WriteAllText($StatusFile, "", $Utf8)

function Write-Status {
    param(
        [string]$Id,
        [string]$State,
        [string]$Message
    )
    $safeMessage = $Message -replace "[|\r\n]", " "
    $line = "$Id|$State|$safeMessage`n"
    [System.IO.File]::AppendAllText($StatusFile, $line, $Utf8)
}

function Read-ManifestTargets {
    if (-not (Test-Path $Manifest)) {
        return @()
    }

    $targets = @()
    foreach ($line in Get-Content -LiteralPath $Manifest) {
        $line = $line.Trim()
        if ($line.Length -eq 0 -or $line.StartsWith("#")) {
            continue
        }

        $fields = $line -split "\|", 7
        if ($fields.Count -lt 7) {
            continue
        }
        for ($i = 0; $i -lt 7; $i++) {
            $fields[$i] = $fields[$i].Trim()
        }

        $id = $fields[0]
        if ([string]::IsNullOrWhiteSpace($id)) {
            continue
        }

        if (-not [string]::IsNullOrWhiteSpace($fields[3])) {
            $targets += @{
                id = "$id-cli"
                kind = "cli"
                source = $fields[3]
            }
        }

        if (-not [string]::IsNullOrWhiteSpace($fields[4])) {
            $targets += @{
                id = "$id-gui"
                kind = "gui"
                folder = $fields[4]
            }
        }
    }
    return $targets
}

$targets = @(Read-ManifestTargets)
if ($targets.Count -eq 0) {
    Write-Status "DONE" "failed" "no targets found in Launcher/programs.txt"
    exit 1
}

$compiler = "D:\toll\mingw64\bin\g++.exe"
if (-not (Test-Path $compiler)) {
    $command = Get-Command "g++" -ErrorAction SilentlyContinue
    if ($null -ne $command) {
        $compiler = $command.Source
    }
}

if ($null -eq $compiler -or -not (Test-Path $compiler)) {
    foreach ($target in $targets) {
        Write-Status $target.id "failed" "compiler not found"
    }
    Write-Status "DONE" "failed" "compiler not found"
    exit 1
}

foreach ($target in $targets) {
    if ($target.kind -eq "cli") {
        Write-Status $target.id "building" "compiling"
        $source = Join-Path $Root $target.source
        $output = Join-Path $Root "Launcher\build\cli\$($target.id).exe"
        $log = Join-Path $LogDir ($target.id + ".log")

        if (-not (Test-Path $source)) {
            Write-Status $target.id "failed" "source missing"
            Set-Content -Path $log -Value "source missing: $source" -Encoding UTF8
            continue
        }

        $text = & $compiler -std=c++17 -O2 -Wall -Wextra $source -o $output 2>&1
        $code = $LASTEXITCODE
        $text | Out-String | Set-Content -Path $log -Encoding UTF8

        if ($code -eq 0) {
            Write-Status $target.id "success" "built"
        } else {
            Write-Status $target.id "failed" "see log"
        }
        continue
    }

    Write-Status $target.id "building" "building GUI"
    $folder = Join-Path $Root $target.folder
    $bat = Join-Path $folder "build_gui.bat"
    $log = Join-Path $LogDir ($target.id + ".log")

    if (-not (Test-Path $bat)) {
        Write-Status $target.id "failed" "build_gui.bat missing"
        Set-Content -Path $log -Value "build_gui.bat missing: $bat" -Encoding UTF8
        continue
    }

    Push-Location $folder
    try {
        $text = & $bat 2>&1
        $code = $LASTEXITCODE
    }
    finally {
        Pop-Location
    }
    $text | Out-String | Set-Content -Path $log -Encoding UTF8

    if ($code -eq 0) {
        Write-Status $target.id "success" "built"
    } else {
        Write-Status $target.id "failed" "see log"
    }
}

Write-Status "DONE" "complete" "all targets processed"
exit 0
