param(
	[string]$PackageDir = ""
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
if (-not $PackageDir) {
	$PackageDir = Join-Path $Root "Packaged\Windows"
}

if (-not (Test-Path $PackageDir)) {
	throw "Packaged folder not found: $PackageDir"
}

$Relay = Join-Path $Root "Tools\PeerRelay\HoldTheLineRelay.exe"
$Updater = Join-Path $Root "Tools\Updater\HoldTheLineUpdater.exe"
if (-not (Test-Path $Relay)) { throw "Missing $Relay. Run Tools\PeerRelay\build.bat first." }
if (-not (Test-Path $Updater)) { throw "Missing $Updater. Run Tools\Updater\build.bat first." }

Copy-Item $Relay (Join-Path $PackageDir "HoldTheLineRelay.exe") -Force
Copy-Item $Updater (Join-Path $PackageDir "HoldTheLineUpdater.exe") -Force
Copy-Item (Join-Path $Root "version.txt") (Join-Path $PackageDir "version.txt") -Force
Copy-Item (Join-Path $Root "Update.ini") (Join-Path $PackageDir "Update.ini") -Force
Copy-Item (Join-Path $Root "Tools\PeerRelay\HOW_TO_SEND.txt") (Join-Path $PackageDir "HOW_TO_SEND.txt") -Force
Write-Host "Staged relay, updater, version.txt, and Update.ini into $PackageDir"
