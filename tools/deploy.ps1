<#
.SYNOPSIS
Builds FluffleBrush and deploys the addon into a Godot project.

.DESCRIPTION
1. Refuses to run while a Godot editor has the target project open (TerraBrush hot-reloads its library).
2. Builds the Windows debug and release libraries, and the Linux ones through WSL.
3. Mirrors demo/addons/terrabrush into the project's addons/terrabrush, bin/ excepted, plus the repo LICENSE.
4. Replaces the project's bin/ with exactly the four libraries the .gdextension lists, which also clears
   the copies Godot leaves behind when it hot-reloads (~libterrabrush...TMP, ~libterrabrush..._0.pdb).

.PARAMETER Project
Root of the Godot project (the folder holding project.godot).

.PARAMETER SkipBuild
Deploy the libraries already in demo/addons/terrabrush/bin without building.

.PARAMETER SkipLinux
Build and deploy only the Windows libraries; the project keeps the Linux ones it has.

.EXAMPLE
tools\deploy.ps1
tools\deploy.ps1 -SkipLinux
#>
param(
    [string]$Project = "C:\Coding Projects\nlr1\nlr1",
    [switch]$SkipBuild,
    [switch]$SkipLinux
)

$ErrorActionPreference = "Stop"

$repo = Split-Path -Parent $PSScriptRoot
$sourceAddon = Join-Path $repo "demo\addons\terrabrush"
$sourceBin = Join-Path $sourceAddon "bin"
$targetAddon = Join-Path $Project "addons\terrabrush"
$targetBin = Join-Path $targetAddon "bin"
$wslDistro = "Ubuntu-24.04"
$wslBuildDir = "~/build/FluffleBrush"
$wslScons = "~/.venvs/scons/bin/scons"

$windowsLibraries = @(
    "libterrabrush.windows.debug.x86_64.dll",
    "libterrabrush.windows.release.x86_64.dll"
)
$linuxLibraries = @(
    "libterrabrush.linux.debug.x86_64.so",
    "libterrabrush.linux.release.x86_64.so"
)

function Assert-EditorClosed {
    $projectPattern = [regex]::Escape(($Project -replace '\\', '/'))
    $editors = Get-CimInstance Win32_Process -Filter "Name = 'godot.exe'" |
        Where-Object { $_.CommandLine -match '--editor' -and (($_.CommandLine -replace '\\', '/') -match $projectPattern) }
    if ($editors) {
        throw "A Godot editor has $Project open (PID $($editors.ProcessId -join ', ')). Close it first: TerraBrush hot-reloads its library."
    }
}

function Invoke-Checked([string]$description, [scriptblock]$command) {
    Write-Host "== $description"
    & $command
    if ($LASTEXITCODE -ne 0) {
        throw "$description failed (exit $LASTEXITCODE)"
    }
}

if (-not (Test-Path (Join-Path $Project "project.godot"))) {
    throw "No project.godot in $Project"
}
Assert-EditorClosed

if (-not $SkipBuild) {
    Push-Location $repo
    try {
        Invoke-Checked "Windows debug build" { python -m SCons platform=windows target=template_debug debug_symbols=yes -j8 }
        Invoke-Checked "Windows release build" { python -m SCons platform=windows target=template_release -j8 }
    } finally {
        Pop-Location
    }

    if (-not $SkipLinux) {
        # Built from a copy inside WSL, so Linux objects and the SCons database stay apart from the Windows build
        $repoInWsl = (wsl -d $wslDistro -- wslpath -a ($repo -replace '\\', '/')).Trim()
        $excludes = "--exclude '.git/' --exclude '.claude/' --exclude '*.obj' --exclude '*.os' --exclude '*.o' --exclude '*.dll' --exclude '*.lib' --exclude '*.pdb' --exclude '*.exp' --exclude '.sconsign*'"
        $linuxBuild = "set -e; mkdir -p ~/build; rsync -a --delete $excludes '$repoInWsl/' $wslBuildDir/; cd $wslBuildDir; $wslScons platform=linux target=template_debug -j`$(nproc); $wslScons platform=linux target=template_release -j`$(nproc)"
        Invoke-Checked "Linux builds (WSL $wslDistro)" { wsl -d $wslDistro -- bash -lc $linuxBuild }
        $binInWsl = "$wslBuildDir/demo/addons/terrabrush/bin"
        $sourceBinInWsl = "$repoInWsl/demo/addons/terrabrush/bin"
        Invoke-Checked "Copy Linux libraries back" { wsl -d $wslDistro -- bash -lc "cp $binInWsl/libterrabrush.linux.*.x86_64.so '$sourceBinInWsl/'" }
    }
}

$deployedLibraries = $windowsLibraries
if (-not $SkipLinux) {
    $deployedLibraries += $linuxLibraries
}
foreach ($library in $deployedLibraries) {
    if (-not (Test-Path (Join-Path $sourceBin $library))) {
        throw "Missing $library in $sourceBin; build it first"
    }
}

Write-Host "== Mirror addon files (bin excepted)"
robocopy $sourceAddon $targetAddon /MIR /XD bin /XF "~*" /NFL /NDL /NJH /NJS /NP | Out-Null
# Robocopy exit codes below 8 mean success
if ($LASTEXITCODE -ge 8) {
    throw "robocopy failed (exit $LASTEXITCODE)"
}
Copy-Item (Join-Path $repo "LICENSE") (Join-Path $targetAddon "LICENSE") -Force

Write-Host "== Replace bin"
New-Item -ItemType Directory -Force $targetBin | Out-Null
$keptLibraries = $windowsLibraries + $linuxLibraries
Get-ChildItem $targetBin -Force | Where-Object { $keptLibraries -notcontains $_.Name } | ForEach-Object {
    Write-Host "   removing $($_.Name)"
    Remove-Item $_.FullName -Recurse -Force
}
foreach ($library in $deployedLibraries) {
    Copy-Item (Join-Path $sourceBin $library) (Join-Path $targetBin $library) -Force
}

Write-Host "Deployed to $targetAddon"
Get-ChildItem $targetBin | Format-Table Name, Length, LastWriteTime -AutoSize

exit 0
