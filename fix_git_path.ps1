# Script to add Git to system PATH if not already present
# Run this script as Administrator

Write-Host "Checking for Git installation..." -ForegroundColor Cyan

# Common Git installation paths
$gitPaths = @(
    "C:\Program Files\Git\cmd",
    "C:\Program Files\Git\bin",
    "C:\Program Files (x86)\Git\cmd",
    "C:\Program Files (x86)\Git\bin",
    "$env:LOCALAPPDATA\Programs\Git\cmd",
    "$env:ProgramFiles\Git\cmd"
)

$gitFound = $false
$gitPath = $null

foreach ($path in $gitPaths) {
    if (Test-Path $path) {
        $gitExe = Join-Path $path "git.exe"
        if (Test-Path $gitExe) {
            Write-Host "Found Git at: $path" -ForegroundColor Green
            $gitPath = $path
            $gitFound = $true
            break
        }
    }
}

if (-not $gitFound) {
    Write-Host "Git not found in common locations. Please check your Git installation." -ForegroundColor Red
    Write-Host "You can install Git from: https://git-scm.com/download/win" -ForegroundColor Yellow
    exit 1
}

# Check if already in PATH
$currentPath = [Environment]::GetEnvironmentVariable("Path", "User")
if ($currentPath -like "*$gitPath*") {
    Write-Host "Git is already in your user PATH!" -ForegroundColor Green
} else {
    Write-Host "Adding Git to user PATH..." -ForegroundColor Yellow
    $newPath = $currentPath + ";" + $gitPath
    [Environment]::SetEnvironmentVariable("Path", $newPath, "User")
    Write-Host "Git added to PATH. Please restart your IDE/terminal for changes to take effect." -ForegroundColor Green
}

# Also check system PATH (requires admin)
$systemPath = [Environment]::GetEnvironmentVariable("Path", "Machine")
if ($systemPath -notlike "*$gitPath*") {
    Write-Host "`nNote: Git is not in system PATH. To add it system-wide, run this script as Administrator." -ForegroundColor Yellow
}

Write-Host "`nCurrent Git version:" -ForegroundColor Cyan
& "$gitPath\git.exe" --version




