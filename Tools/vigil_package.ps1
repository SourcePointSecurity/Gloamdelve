# Create a separate Windows build. The production 1.0 folder and all QA/player saves are left alone.
# Pass a new tag for each attempt. Staging under Saved uses the same volume as Dist.
param(
    [ValidateSet("Development","Shipping")][string]$Config="Development",
    [Parameter(Mandatory=$true)][ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag,
    [ValidateRange(1,32)][int]$Workers=2,
    [switch]$GameOnly,
    [string]$ShippingRoot="",
    [string]$EngineHome="$HOME\Epic Games\UE_5.9"
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath (Split-Path $PSScriptRoot -Parent)).Path
Set-Location -LiteralPath $root
$env:UE_SKIP_UBT_SDK_SETUP = '1'   # UAT and UBT already validated this machine's SDK
$uat = Join-Path $EngineHome 'Engine\Build\BatchFiles\RunUAT.bat'
$stage = Join-Path $root "Saved\VigilStage_$Tag"
$log = Join-Path $root "Saved\VigilPackage_$Tag.log"
$target = Join-Path $root "Dist\Gloamdelve 2.0"
# Keep staging and the final folder together on the selected local disk. This
# is a versioned new build. Never replace any existing stage or release.
if ($ShippingRoot) {
    if ($Config -ne 'Shipping' -or ![System.IO.Path]::IsPathFullyQualified($ShippingRoot) -or $ShippingRoot -notmatch '^[a-zA-Z]:\\[^\\]') { throw 'Use a local absolute Shipping destination' }
    $dest = [System.IO.Path]::GetFullPath($ShippingRoot)
    if (!(Test-Path -LiteralPath $dest)) { New-Item -ItemType Directory -Path $dest | Out-Null }
    $dest = (Resolve-Path -LiteralPath $dest).Path
    if ((Get-Item -LiteralPath $dest).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Choose a regular folder for the release' }
    $stage = Join-Path $dest "VigilStage_$Tag"
    $target = Join-Path $dest "Gloamdelve 2.0"
}
if ((Test-Path -LiteralPath $stage) -or (Test-Path -LiteralPath $log)) { throw 'Use a fresh packaging tag. Staging must be empty.' }
if ($GameOnly -and $Config -ne 'Shipping') { throw 'Use -GameOnly with -Config Shipping' }
if ($Config -eq 'Shipping' -and !$GameOnly -and (Test-Path -LiteralPath $target)) { throw "Release already present in $target" }
$required = @($uat, "$root\Gloamdelve.uproject", "$root\Content\Learned\Arrivals.txt", "$root\Content\Learned\FirstUses.txt", "$root\Build\Windows\Application.ico", "$root\Content\Splash\Splash.bmp")
if ($GameOnly) {
    $required += @("$root\Binaries\Win64\UnrealEditor-Gloamdelve.dll", "$root\Content\Characters\Mannequins\Meshes\SK_Mannequin.uasset")
    $clips = @(Get-ChildItem -LiteralPath "$root\Content\Bodies\Clips" -File -Filter 'A_*.uasset')
    if ($clips.Count -ne 358) { throw 'Rebuild the 358 animations first. See Docs/ANIMATIONS_2_0.md.' }
} else {
    $required += "$root\Docs\FIELD_GUIDE.html"
}
foreach ($file in $required) {
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing $file" }
}
# A successful editor build is a prerequisite. Do not run the editor and cook commandlet against this project together.
$editors = Get-CimInstance Win32_Process -Filter "Name LIKE 'UnrealEditor%'" | Where-Object { $_.CommandLine -match 'Gloamdelve\.uproject' }
if ($editors) { throw "Finish current Gloamdelve editor tasks before cooking ($($editors.ProcessId))" }
$space = Get-PSDrive -Name $root.Substring(0,1)
$stagingSpace = Get-PSDrive -Name $stage.Substring(0,1)
if ($stagingSpace.Free -lt 25GB) { throw "Less than 25 GiB available for the staged game" }
if ($space.Free -lt 10GB) { throw "Less than 10 GiB available for compiler and cooker temporary files" }
$unused = [Math]::Max(1, [Environment]::ProcessorCount - [Math]::Min(4, $Workers))
$shaderArgs = "[DevOptions.Shaders]:NumUnusedShaderCompilingThreads=$unused"
if (Test-Path "$root\Build\Windows\PipelineCaches\*.spc") { $shaderArgs += ',[DevOptions.Shaders]:NeedsShaderStableKeys=true' }
$arguments = @('BuildCookRun', "-project=$root\Gloamdelve.uproject", '-platform=Win64', "-clientconfig=$Config",
    '-build', '-skipbuildeditor', '-cook', '-stage', '-pak', '-iostore', '-package', '-compressed',
    "-stagingdirectory=$stage", '-map=/Game/Maps/L_Delve', '-prereqs', '-nodebuginfo',
    '-nop4', '-unattended', '-utf8output', "-ubtargs=-WaitMutex -MaxParallelActions=$Workers",
    "-AdditionalCookerOptions=-corelimit=6 -ini:Engine:$shaderArgs")
Write-Output "Building $Config in $stage"
# UAT can emit normal messages to stderr through cmd.exe; inspect the exit status and final artifact.
$ErrorActionPreference = 'Continue'
& $uat @arguments *> $log
$status = $LASTEXITCODE
$ErrorActionPreference = 'Stop'
Get-Content -LiteralPath $log -Tail 8
if ($status -ne 0) { throw "BuildCookRun exited $status" }
$made = Join-Path $stage 'Windows'
if (-not (Test-Path -LiteralPath "$made\Gloamdelve.exe")) { throw "Missing $made\Gloamdelve.exe" }
if ($Config -eq 'Shipping' -and !$GameOnly) {
    if (Test-Path -LiteralPath $target) { throw "Existing release protected at $target" }
    & python -B -u "$PSScriptRoot\release\make_release.py" $made $target
    if ($LASTEXITCODE -ne 0) { throw 'Release assembly failed' }
    $made = $target
}
$checks = @('--files')
if ($GameOnly) { $checks += '--stage' }
& python -B "$PSScriptRoot\check_release.py" $made @checks
if ($LASTEXITCODE -ne 0) { throw 'Packaged file checks failed' }
if ($GameOnly) { Write-Output "Playable stage verified in $made. The separate player guides are available with the release." }
else { Write-Output "Package verified in $made" }
