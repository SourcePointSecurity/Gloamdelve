# Builds the playable copy of the game into Dist\Windows, with console, log and tours.
# With -Config Shipping: the release, into "Dist\Gloamdelve 1.0". Dist\Windows and the heroes in it stay as they are.
# Then: python Tools\check_release.py
# Build GloamdelveEditor first: that step is skipped here because it is refused while any Unreal editor is open.
# Held to a few jobs at once, and stops only its own processes if the computer is nearly out of memory.
param([string] $Config = "Development", [switch] $Again, [switch] $Pipelines, [int] $Compilers = 4)
# -Pipelines: also writes the lasting names of all shaders, which Tools\pipelines.ps1 needs. Later builds do so by themselves once there is a recording.
$root = Split-Path $PSScriptRoot -Parent
$uat = "C:\Program Files\Epic Games\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat"
$log = "$root\Saved\package.log"
$release = $Config -eq "Shipping"
$archive = if ($release) { "$root\Saved\Release" } else { "$root\Dist" }
$made = "$archive\Windows"
New-Item -ItemType Directory -Force (Split-Path $log) | Out-Null
$names = if ($Pipelines -or (Test-Path "$root\Build\Windows\PipelineCaches\*.spc")) { ",[DevOptions.Shaders]:NeedsShaderStableKeys=true" } else { "" }
# What our own play has learned about the regions comes with the game (Tools\learned.py). Without it a new player's first floors stutter.
foreach ($name in "Arrivals.txt", "FirstUses.txt") { if (-not (Test-Path "$root\Content\Learned\$name")) { "MISSING: Content\Learned\$name. Run: python Tools\learned.py" } }
$line = "BuildCookRun -project=$root\Gloamdelve.uproject -platform=Win64 -clientconfig=$Config -build -skipbuildeditor -cook -stage -pak -iostore -package -archive " +
	"-archivedirectory=$archive -map=/Game/Maps/L_Delve -prereqs -nodebuginfo -nop4 -unattended -utf8output " +
	"`"-ubtargs=-WaitMutex -MaxParallelActions=$Compilers`" " +       # another project may be building: wait for it, or the tool says "SDK not found"
	"`"-AdditionalCookerOptions=-ini:Engine:[DevOptions.Shaders]:NumUnusedShaderCompilingThreads=$([Math]::Max(1, [Environment]::ProcessorCount - 2))$names`""
if ($Again) { $line += " -iterate" }
# Heroes made in the playable copy live inside it, so keep them safe while it is replaced.
$heroes = "$root\Dist\Windows\Gloamdelve\Saved\SaveGames"
$safe = "$root\Saved\HeroBackups\$(Get-Date -Format yyyyMMdd_HHmmss)"
if (-not $release -and (Test-Path "$heroes\*")) { New-Item -ItemType Directory -Force $safe | Out-Null; Copy-Item "$heroes\*" $safe -Recurse; "heroes copied to $safe" }
if ($release) {
	if (-not (Test-Path "$root\Build\Windows\Application.ico") -or -not (Test-Path "$root\Content\Splash\Splash.bmp")) { "STOPPED: icon or splash is missing. Run python Tools\release\make_icon.py"; exit 1 }
	if (Test-Path $made) { Remove-Item -Recurse -Force $made }          # what a run before this one left, never a player's folder
}
$began = Get-Date
$job = Start-Process $env:ComSpec -ArgumentList "/d /s /c `"`"$uat`" $line > `"$log`" 2>&1`"" -PassThru -WindowStyle Hidden
$null = $job.Handle
$least = 999
while (-not $job.HasExited) {
	$free = (Get-CimInstance Win32_OperatingSystem).FreeVirtualMemory / 1MB
	if ($free -lt $least) { $least = $free }
	if ($free -lt 2.0) { taskkill /T /F /PID $job.Id | Out-Null; "STOPPED: memory nearly gone"; break }
	Start-Sleep -Seconds 2
}
$job.WaitForExit(5000) | Out-Null
"exit $($job.ExitCode) after $([math]::Round(((Get-Date) - $began).TotalSeconds)) s, lowest free commit $([math]::Round($least, 1)) GB"
if ((Test-Path "$safe\*") -and -not (Test-Path "$heroes\*")) { New-Item -ItemType Directory -Force $heroes | Out-Null; Copy-Item "$safe\*" $heroes -Recurse; "heroes put back" }
"--- Problems"
Select-String -Path $log -Pattern 'error C\d+|error LNK|: Error:|ERROR:|Missing|BUILD FAILED|BUILD SUCCESSFUL|ExitCode=' | Select-Object -ExpandProperty Line -Unique | Select-Object -First 30
"--- Result"
$code = $job.ExitCode
if ($release -and $code -eq 0) {
	$made = "$root\Dist\Gloamdelve 1.0"
	python "$PSScriptRoot\release\make_release.py" "$archive\Windows" $made
	if ($LASTEXITCODE -ne 0) { "the release folder could not be made"; $code = 1 }
}
if (Test-Path $made) {
	Get-ChildItem $made | Select-Object Name, Length | Format-Table -AutoSize | Out-String
	"{0:N0} MB in all" -f ((Get-ChildItem $made -Recurse -File | Measure-Object Length -Sum).Sum / 1MB)
}
exit $code
