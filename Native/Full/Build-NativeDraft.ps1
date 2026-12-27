#requires -Version 5.1
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)] [string] $Zig,
    [string] $OutputPath = (Join-Path $env:TEMP 'GameCompReady.exe'),
    [switch] $Testing,
    [ValidatePattern('^[0-9A-Fa-f]{64}$')] [string] $UpdatePublisherSha256,
    # Retain the former public-build switch for existing callers. Artwork is always excluded.
    [switch] $OmitGameIcons
)
$ErrorActionPreference = 'Stop'
if (-not (Test-Path -LiteralPath $Zig -PathType Leaf)) { throw 'Zig compiler not found.' }
$Zig = (Resolve-Path -LiteralPath $Zig).Path
$files = 'Main.cpp','Display.cpp','DisplayState.cpp','DisplayController.cpp','DesktopIcons.cpp','VideoMode.cpp','Programs.cpp','Profile.cpp','Gui.cpp','LogView.cpp','CheckboxStyle.cpp','SettingsDialog.cpp','Runner.cpp','Shortcuts.cpp','Diagnostics.cpp','Tray.cpp','Translation.cpp','WindowPlacement.cpp','LauncherGeometry.cpp','DisplayTopologyV4.cpp','TopologyV4Storage.cpp','TopologyV4Windows.cpp','TopologyV4Lifecycle.cpp','TopologyV4Guard.cpp','TopologyV4JournalLease.cpp','TopologyV4TransactionAdapter.cpp','TopologyV4Finalize.cpp','TopologyV4FinalMarker.cpp','TopologyV4FinalizeAdapter.cpp','TopologyV4Production.cpp','TopologyV4Plan.cpp','DisplayFlow.cpp'
$files += 'GameResolution.cpp','InfoDialog.cpp','WindowSnapshot.cpp','FaceitReady.cpp','UiIcons.cpp','HoverTracking.cpp','Updates.cpp','AmdGameColors.cpp','NvidiaGameColors.cpp','GameColorSession.cpp','GameAudio.cpp','ProfileSaveDialog.cpp','LauncherPane.cpp'
$testingFlags = @()
if ($Testing) { $testingFlags += '-DCS2_NATIVE_TESTING' }
$resource = Join-Path ([IO.Path]::GetTempPath()) ('CS2-native-' + [guid]::NewGuid().ToString('N') + '.res')
$helperResource = $resource + '.updater.res'
$publisherHeader = $resource + '.h'
$OutputPath = [IO.Path]::GetFullPath($OutputPath)
$targetDir = Split-Path -Parent $OutputPath
if (Test-Path -LiteralPath (Join-Path $targetDir 'Assets\GameIcons')) {
    throw 'Build to a folder without legacy game artwork.'
}
$updateFlags = @()
$updateLibraries = '-lwinhttp','-lbcrypt','-lwintrust','-lcrypt32'
if ($UpdatePublisherSha256) {
    Set-Content -LiteralPath $publisherHeader -Value ('#define GCR_UPDATE_PUBLISHER_SHA256 L"' + $UpdatePublisherSha256 + '"') -Encoding ascii
    $updateFlags = '-include',$publisherHeader
}
Push-Location $PSScriptRoot
try {
    & $Zig rc /fo $resource 'CS2-Launcher-Native.rc'
    if ($LASTEXITCODE -ne 0) { throw 'Resource build failed.' }
    & $Zig c++ -target x86_64-windows-gnu -std=c++17 -Wall -Wextra -Wpedantic -Werror -O2 -municode '-Wl,--subsystem,windows' @testingFlags @updateFlags @files $resource -o $OutputPath -luser32 -lgdi32 -lshell32 -ladvapi32 -lversion -lole32 -loleaut32 -luuid -ldwmapi -luxtheme -lcomdlg32 -luiautomationcore -lgdiplus -lcomctl32 @updateLibraries
    if ($LASTEXITCODE -ne 0) { throw "Native draft build failed ($LASTEXITCODE)." }
    $updater = Join-Path $targetDir 'GameCompReady-Updater.exe'
    & $Zig rc /fo $helperResource 'GameCompReady-Updater.rc'
    if ($LASTEXITCODE -ne 0) { throw 'Updater resource build failed.' }
    & $Zig c++ -target x86_64-windows-gnu -std=c++17 -Wall -Wextra -Wpedantic -Werror -O2 -municode '-Wl,--subsystem,windows' @updateFlags Updates.cpp UpdateInstaller.cpp $helperResource -o $updater -luser32 -lshell32 -lversion -lole32 @updateLibraries
    if ($LASTEXITCODE -ne 0) { throw "Native updater build failed ($LASTEXITCODE)." }
    Write-Output "Built GameCompReady: $OutputPath"
} finally { Pop-Location; Remove-Item -LiteralPath $resource,$helperResource,$publisherHeader -Force -ErrorAction SilentlyContinue }
