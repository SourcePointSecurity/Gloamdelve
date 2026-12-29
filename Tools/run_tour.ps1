# Plays one tour file in an off-screen copy of the game and prints what happened.
# Stops only the game process it started, and does so early if the computer is nearly out of memory.
param(
	[Parameter(Mandatory)] [string] $Tour,
	[string] $Extra = "-GloamAuto=1 -GloamSeed=1234",
	[int] $Limit = 240,
	[string] $Size = "1600x900",
	[switch] $Packaged          # play the finished copy in Dist instead of the project
)
$root = Split-Path $PSScriptRoot -Parent
$engine = "$HOME\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe"
$file = Join-Path $PSScriptRoot "tours\$Tour.txt"
if (-not (Test-Path $file)) { throw "No tour called $Tour" }
$w, $h = $Size.Split('x')
$log = Join-Path $root "Saved\Tour\$Tour.log"
New-Item -ItemType Directory -Force (Split-Path $log) | Out-Null
$line = "$root\Gloamdelve.uproject /Game/Maps/L_Delve -game -AgentMode -ResX=$w -ResY=$h -AgentSeed=1234 $Extra -GloamTour=$file -ExitTimeout=$Limit -ModelContextProtocolPort=8017 -abslog=$log -ini:Engine:[DevOptions.Shaders]:WorkerProcessPriority=0,[DevOptions.Shaders]:PercentageUnusedShaderCompilingThreads=75"      # six shader helpers at normal priority: below it they starve when the PC is busy, and materials stay checkered
$saved = "$root\Saved"
if ($Packaged) {
	$engine = "$root\Dist\Windows\Gloamdelve\Binaries\Win64\Gloamdelve.exe"
	if (-not (Test-Path $engine)) { throw "The game is not packaged yet" }
	$saved = "$root\Dist\Windows\Gloamdelve\Saved"
	$log = "$root\Saved\Tour\packaged_$Tour.log"
	$line = "-RenderOffscreen -windowed -ForceRes -ResX=$w -ResY=$h -unattended $Extra -GloamTour=$file -abslog=$log"
}
$env:UE_SKIP_UBT_SDK_SETUP = '1'          # else the game asks the build tool about consoles first and waits as long as anybody compiles anything
$began = Get-Date
$game = Start-Process $engine -ArgumentList $line -PassThru -WindowStyle Hidden
$least = 999
while (-not $game.HasExited) {
	$free = (Get-CimInstance Win32_OperatingSystem).FreeVirtualMemory / 1MB
	if ($free -lt $least) { $least = $free }
	$spent = ((Get-Date) - $began).TotalSeconds
	if ($free -lt 2.5) { Stop-Process -Id $game.Id -Force; "STOPPED: memory nearly gone"; break }
	if ($spent -gt $Limit + 20) { Stop-Process -Id $game.Id -Force; "STOPPED: over the time limit"; break }
	Start-Sleep -Milliseconds 2000
}
$game.WaitForExit(5000) | Out-Null
"exit $($game.ExitCode) after $([math]::Round(((Get-Date) - $began).TotalSeconds)) s, lowest free commit $([math]::Round($least, 1)) GB"
"--- Game log"
Select-String -Path $log -Pattern 'LogGloam' | ForEach-Object { $_.Line -replace '^\[[\d.]+-([\d.]+):(\d+)\]\[\s*\d+\]', '$1 ' }
"--- Errors"
Select-String -Path $log -Pattern 'Error:|Fatal|Ensure condition|Assertion failed' | ForEach-Object { $_.Line -replace '^\[[^\]]*\]\[[^\]]*\]', '' } | Select-Object -Unique -First 25
"--- Pictures"
Get-ChildItem (Join-Path $saved "Tour") -Filter *.png -ErrorAction Ignore | Where-Object LastWriteTime -gt $began | ForEach-Object { "$($_.Name) $([math]::Round($_.Length / 1KB)) KB" }
