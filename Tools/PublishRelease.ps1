param(
	[string]$Version = "",
	[switch]$SkipPackage
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root

$env:Path = [System.Environment]::GetEnvironmentVariable("Path", "Machine") + ";" + [System.Environment]::GetEnvironmentVariable("Path", "User")

if (-not $Version) {
	$Version = (Get-Content (Join-Path $Root "version.txt") -Raw).Trim()
}
if (-not $Version) {
	throw "version.txt is empty. Set a version such as 0.1.1."
}

$Tag = if ($Version.StartsWith("v")) { $Version } else { "v$Version" }
$PlainVersion = $Tag.TrimStart("v")
Set-Content -Path (Join-Path $Root "version.txt") -Value $PlainVersion -NoNewline
Add-Content -Path (Join-Path $Root "version.txt") -Value ""

Write-Host "Building helper tools..."
& (Join-Path $Root "Tools\PeerRelay\build.bat")
if ($LASTEXITCODE -ne 0) { throw "Relay helper build failed." }
& (Join-Path $Root "Tools\Updater\build.bat")
if ($LASTEXITCODE -ne 0) { throw "Updater helper build failed." }

$PackageDir = Join-Path $Root "Packaged\Windows"
if (-not $SkipPackage) {
	$Uat = "D:\UE_5.5\Engine\Build\BatchFiles\RunUAT.bat"
	$Project = Join-Path $Root "HoldTheLine.uproject"
	$Archive = Join-Path $Root "Packaged"
	Write-Host "Packaging Windows build. This can take a long time..."
	& $Uat BuildCookRun -project="$Project" -noP4 -platform=Win64 -clientconfig=Shipping -cook -build -stage -pak -archive -archivedirectory="$Archive" -utf8output
	if ($LASTEXITCODE -ne 0) { throw "Unreal packaging failed." }
}

& (Join-Path $Root "Tools\StagePackagedHelpers.ps1") -PackageDir $PackageDir

$ZipPath = Join-Path $Root "Packaged\HoldTheLine-Windows.zip"
if (Test-Path $ZipPath) { Remove-Item $ZipPath -Force }
Write-Host "Zipping $PackageDir ..."
# Compress-Archive and ZipFile.CreateFromDirectory write Windows '\' entries.
# The 0.1.0 updater treats those directory names as files and fails to unpack.
$Tar = Get-Command tar -ErrorAction SilentlyContinue
if (-not $Tar) {
	throw "tar.exe is required to build a release zip with forward-slash paths."
}
Push-Location $PackageDir
try {
	& tar -a -cf $ZipPath *
	if ($LASTEXITCODE -ne 0) { throw "tar failed to create $ZipPath" }
} finally {
	Pop-Location
}
Add-Type -AssemblyName System.IO.Compression.FileSystem
$ZipCheck = [System.IO.Compression.ZipFile]::OpenRead($ZipPath)
try {
	$BadEntries = @($ZipCheck.Entries | Where-Object { $_.FullName -like "*\*" })
	if ($BadEntries.Count -gt 0) {
		throw "Release zip still contains Windows path separators. Testers on 0.1.0 cannot unpack that archive."
	}
	$VersionEntry = $ZipCheck.Entries | Where-Object { $_.FullName -eq "version.txt" }
	if (-not $VersionEntry) {
		throw "Release zip is missing version.txt at the archive root."
	}
} finally {
	$ZipCheck.Dispose()
}

$OwnerRepo = gh repo view --json nameWithOwner --jq .nameWithOwner
if (-not $OwnerRepo) {
	throw "GitHub repo is not available. Run gh auth login, then create or link the repo."
}

Write-Host "Publishing GitHub release $Tag to $OwnerRepo ..."
$Existing = gh release view $Tag --json tagName --jq .tagName 2>$null
if ($Existing) {
	gh release upload $Tag $ZipPath (Join-Path $Root "version.txt") --clobber
} else {
	gh release create $Tag $ZipPath (Join-Path $Root "version.txt") --title "Hold the Line $PlainVersion" --notes "Windows test build $PlainVersion. Testers can press Update on the home screen after the first install."
}

Write-Host "Published $Tag"
Write-Host "Testers press UPDATE on the home screen. No GitHub login is required for a public repo."
