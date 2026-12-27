# Build Windows Setup Installer for Vaani using Inno Setup 6
$ErrorActionPreference = "Stop"

$root = $PSScriptRoot
$ver = (Get-Content -Path (Join-Path $root "VERSION")).Trim()
$distDir = Join-Path $root "dist\Vaani-v$ver-windows-x64"

if (-not (Test-Path (Join-Path $distDir "Vaani.exe"))) {
    throw "Missing deployed portable directory at $distDir. Run package_release.ps1 first."
}

$iscc = (Get-Command iscc.exe -ErrorAction SilentlyContinue).Source
if (-not $iscc) {
    foreach ($p in @(
        "${env:LOCALAPPDATA}\Programs\Inno Setup 6\ISCC.exe",
        "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe",
        "${env:ProgramFiles}\Inno Setup 6\ISCC.exe"
    )) {
        if (Test-Path $p) { $iscc = $p; break }
    }
}
if (-not $iscc) {
    throw "Inno Setup 6 (ISCC.exe) not found."
}

$iss = Join-Path $root "packaging\vaani.iss"
& $iscc "/DMyAppVersion=$ver" $iss
if ($LASTEXITCODE -ne 0) {
    throw "ISCC.exe failed with exit code $LASTEXITCODE"
}

$setupExe = Join-Path $root "dist\Vaani-Setup-v$ver-x64.exe"
$sizeMb = [math]::Round((Get-Item $setupExe).Length / 1MB, 2)
Write-Host "Installer built: $setupExe ($sizeMb MB)" -ForegroundColor Green
