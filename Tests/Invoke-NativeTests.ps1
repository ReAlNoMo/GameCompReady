#requires -Version 5.1
[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$Zig)
$ErrorActionPreference = 'Stop'
if (-not (Test-Path -LiteralPath $Zig -PathType Leaf)) { throw 'Zig compiler not found.' }
$Zig = (Resolve-Path -LiteralPath $Zig).Path
$root = Split-Path $PSScriptRoot -Parent
$cases = @(
    @{Name='DesktopIcons'; Sources=@('Native/Full/DesktopIcons.cpp')},
    @{Name='AsyncUiCom'; Sources=@('Native/Full/DesktopIcons.cpp')},
    @{Name='Diagnostics'; Sources=@('Native/Full/Diagnostics.cpp')},
    @{Name='ElevationGuard'; Sources=@()},
    @{Name='Display'; Sources=@('Native/Full/VideoMode.cpp','Native/Full/Display.cpp')},
    @{Name='DisplayFlow'; Sources=@('Native/Full/DisplayFlow.cpp')},
    @{Name='DisplayController'; Sources=@('Native/Full/DisplayController.cpp')},
    @{Name='DisplayIdentityLive'; Sources=@('Native/Full/Display.cpp','Native/Full/DisplayState.cpp')},
    @{Name='DisplayState'; Sources=@('Native/Full/DisplayState.cpp')},
    @{Name='IconSnapshot'; Sources=@('Native/Full/DesktopIcons.cpp')},
    @{Name='GameColorSession'; Sources=@('Native/Full/GameColorSession.cpp','Native/Full/AmdGameColors.cpp','Native/Full/NvidiaGameColors.cpp'); Options=@('-luiautomationcore','-lwintrust','-lcrypt32')},
    @{Name='GuiHeadless'; Sources=@('Native/Full/Gui.cpp','Native/Full/LauncherPane.cpp','Native/Full/LogView.cpp','Native/Full/CheckboxStyle.cpp','Native/Full/UiIcons.cpp','Native/Full/HoverTracking.cpp')},
    @{Name='HoverTracking'; Sources=@('Native/Full/HoverTracking.cpp')},
    @{Name='SettingsTooltips'; Sources=@('Native/Full/SettingsDialog.cpp','Native/Full/UiIcons.cpp')},
    @{Name='InfoDialog'; Sources=@('Native/Full/InfoDialog.cpp')},
    @{Name='FaceitReady'; Sources=@('Native/Full/FaceitReady.cpp')},
    @{Name='GameResolution'; Sources=@('Native/Full/GameResolution.cpp')},
    @{Name='LauncherGeometry'; Sources=@('Native/Full/LauncherGeometry.cpp')},
    @{Name='LaunchSpec'; Sources=@('Native/Full/Programs.cpp')},
    @{Name='Profile'; Sources=@()},
    @{Name='ProfilePersistence'; Sources=@()},
    @{Name='Runner'; Sources=@('Native/Full/Runner.cpp','Native/Full/Programs.cpp')},
    @{Name='WindowSnapshot'; Sources=@('Native/Full/WindowSnapshot.cpp')},
    @{Name='RefreshSelection'; Sources=@('Native/Full/Display.cpp')},
    @{Name='Shortcuts'; Sources=@('Native/Full/Shortcuts.cpp')},
    @{Name='ShortcutChoice'; Sources=@('Native/Full/Shortcuts.cpp')},
    @{Name='ShortcutPlacement'; Sources=@('Native/Full/DesktopIcons.cpp')},
    @{Name='Translation'; Sources=@('Native/Full/Translation.cpp')},
    @{Name='Updates'; Sources=@('Native/Full/Updates.cpp'); Options=@('-DGCR_UPDATE_TESTING','-lwinhttp','-lbcrypt','-lwintrust','-lcrypt32')},
    @{Name='TopologyV4'; Sources=@('Native/Full/DisplayTopologyV4.cpp')},
    @{Name='TopologyPlanV4'; Sources=@('Native/Full/TopologyV4Plan.cpp')},
    @{Name='TopologyPlanLiveV4'; Sources=@('Native/Full/TopologyV4Plan.cpp','Native/Full/TopologyV4Windows.cpp','Native/Full/DisplayTopologyV4.cpp')},
    @{Name='TopologyFinalizeV4'; Sources=@('Native/Full/TopologyV4Finalize.cpp')},
    @{Name='FinalizeAdapterV4'; Sources=@('Native/Full/TopologyV4FinalizeAdapter.cpp','Native/Full/TopologyV4Finalize.cpp','Native/Full/TopologyV4FinalMarker.cpp')},
    @{Name='TopologyGuardV4'; Sources=@('Native/Full/TopologyV4Guard.cpp')},
    @{Name='JournalLeaseV4'; Sources=@('Native/Full/TopologyV4JournalLease.cpp','Native/Full/TopologyV4Storage.cpp')},
    @{Name='TransactionAdapterV4'; Sources=@('Native/Full/TopologyV4TransactionAdapter.cpp','Native/Full/TopologyV4JournalLease.cpp','Native/Full/TopologyV4Storage.cpp','Native/Full/TopologyV4Windows.cpp')},
    @{Name='TopologyFinalMarkerV4'; Sources=@('Native/Full/TopologyV4FinalMarker.cpp')},
    @{Name='TopologyStorageV4'; Sources=@('Native/Full/TopologyV4Storage.cpp')},
    @{Name='TopologySnapshotV4'; Sources=@('Native/Full/TopologyV4Storage.cpp')},
    @{Name='TopologyJournalSemanticsV4'; Sources=@('Native/Full/TopologyV4Storage.cpp')},
    @{Name='TopologyLifecycleV4'; Sources=@('Native/Full/TopologyV4Lifecycle.cpp','Native/Full/DisplayTopologyV4.cpp')},
    @{Name='TopologyProductionV4'; Sources=@('Native/Full/TopologyV4Production.cpp','Native/Full/TopologyV4TransactionAdapter.cpp','Native/Full/TopologyV4JournalLease.cpp','Native/Full/TopologyV4Storage.cpp','Native/Full/TopologyV4Windows.cpp','Native/Full/TopologyV4Lifecycle.cpp','Native/Full/DisplayTopologyV4.cpp','Native/Full/TopologyV4Guard.cpp','Native/Full/TopologyV4FinalizeAdapter.cpp','Native/Full/TopologyV4Finalize.cpp','Native/Full/TopologyV4FinalMarker.cpp','Native/Full/DesktopIcons.cpp')},
    @{Name='VideoDetection'; Sources=@('Native/Full/VideoMode.cpp')}
)
$known = @($cases | ForEach-Object { 'Test-Native' + $_.Name + '.cpp' })
$unknown = @(Get-ChildItem -LiteralPath $PSScriptRoot -Filter 'Test-Native*.cpp' -File | Where-Object { $_.Name -notin $known })
if ($unknown.Count) { throw ('Unmapped native tests: ' + (($unknown | ForEach-Object Name) -join ', ')) }
$tempRoot = [IO.Path]::Combine([IO.Path]::GetTempPath(), 'CS2-NativeTests-' + [guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($tempRoot)
$failures = [System.Collections.Generic.List[string]]::new()
Push-Location $root
try {
    foreach ($case in $cases) {
        $name = $case.Name
        $binary = [IO.Path]::Combine($tempRoot, $name + '.exe')
        $sources = @('Tests/Test-Native' + $name + '.cpp') + $case.Sources
        $options = $case.Options
        & $Zig c++ -target x86_64-windows-gnu -std=c++17 -Wall -Wextra -Wpedantic -Werror -I Native/Full @sources -o $binary -luser32 -lgdi32 -lshell32 -ladvapi32 -lversion -lole32 -loleaut32 -luuid -lgdiplus -ldwmapi -lcomctl32 @options
        if ($LASTEXITCODE -ne 0) { $failures.Add("$name (compile exit $LASTEXITCODE)"); Write-Host "FAIL $name (compile)"; continue }
        & $binary
        if ($LASTEXITCODE -ne 0) { $failures.Add("$name (test exit $LASTEXITCODE)"); Write-Host "FAIL $name (test)" }
        else { Write-Host "PASS $name" }
    }
} finally {
    Pop-Location
    foreach ($case in $cases) { $file = [IO.Path]::Combine($tempRoot, $case.Name + '.exe'); if ([IO.File]::Exists($file)) { [IO.File]::Delete($file) } }
    if ([IO.Directory]::Exists($tempRoot) -and [IO.Directory]::GetFileSystemEntries($tempRoot).Count -eq 0) { [IO.Directory]::Delete($tempRoot) }
}
if ($failures.Count) { throw ('Native test failures: ' + ($failures -join '; ')) }
Write-Host ("All {0} native tests passed." -f $cases.Count)
