# Installs the toolchain and Renode on Windows 10/11.
#   powershell -ExecutionPolicy Bypass -File scripts\setup_windows.ps1
# Open a new PowerShell window afterwards so the PATH changes apply.
$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"
$RenodeVersion = "1.17.1"
$RenodeDir = "C:\renode"

$packages = @(
    "Arm.GnuArmEmbeddedToolchain",
    "Kitware.CMake",
    "Ninja-build.Ninja",
    "Git.Git"
)
foreach ($id in $packages) {
    Write-Host "==> winget install $id"
    winget install -e --id $id --accept-package-agreements --accept-source-agreements
}

if (-not (Test-Path "$RenodeDir\renode.exe")) {
    $zip = "$env:TEMP\renode-$RenodeVersion.zip"
    Write-Host "==> Downloading Renode $RenodeVersion"
    curl.exe -L -o $zip "https://github.com/renode/renode/releases/download/v$RenodeVersion/renode-$RenodeVersion.windows-portable.zip"
    Write-Host "==> Extracting to $RenodeDir"
    tar -xf $zip -C $env:TEMP
    Move-Item "$env:TEMP\renode_$RenodeVersion-portable" $RenodeDir
    Get-ChildItem $RenodeDir -Recurse | Unblock-File
    Remove-Item $zip -Force
}

$parts = [Environment]::GetEnvironmentVariable("Path", "User") -split ";" | Where-Object { $_ }
if ($parts -notcontains $RenodeDir) {
    $parts += $RenodeDir
    [Environment]::SetEnvironmentVariable("Path", ($parts -join ";"), "User")
    Write-Host "==> Added $RenodeDir to your user PATH"
}

Write-Host "==> Done. Open a new PowerShell window, then run:"
Write-Host "    cmake --preset debug"
Write-Host "    cmake --build --preset debug"
