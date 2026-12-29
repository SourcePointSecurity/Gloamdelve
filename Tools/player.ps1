# Lets the game play itself (Dev/GloamPlayer.cpp), one class after the other, and prints a page of what came of it.
#   Tools\player.ps1                                            all 60 classes, five floors or 20 minutes each
#   Tools\player.ps1 -Classes Harrier,Wizard -Floors 10 -Minutes 40 -Speed 2
#   Tools\player.ps1 -Classes all -From 21 -Floors 5            a hero of that depth, with fair level and gear
#   Tools\player.ps1 -Development Saved\VigilStage_Dev01\Windows -Headless -Classes Coralwright -Floors 5 -FloorSeed 1234
# Use -Headless for simulated pad events via the player controller. Omit for actual Slate and rendering.
# Every class gets a process of its own, so that memory begins anew and a crash costs one class only. Nothing is ever saved: the hero
# lives for the session. Stops only the game process it started, and does so early when the computer is nearly out of memory.
# The tables stay in Saved\Player (one row a floor, one for each trouble with place and seed). -Only prints the page of old tables again.
param(
	[string[]] $Classes = @("all"),
	[int] $Floors = 5,                  # to be left behind by each class; 0: only the time counts
	[double] $Minutes = 20,             # on the wall, for each class, without the start of the game
	[int] $From = 1,
	[ValidateRange(1, 4)] [double] $Speed = 1,
	[ValidateSet("new", "fair", "sharp")] [string] $Skill = "fair",
	[int] $Seed = 1,                    # of what the player chooses, and of the hero
	[int] $FloorSeed = 0,               # -GloamSeed: every floor from this number. 0: floors as they come
	[int] $Total = 0,                   # minutes for everything together; 0: no such limit. Classes that no longer fit are left out
	[string] $Size = "1280x720",
	[string] $Extra = "",
	[switch] $Packaged,                 # old path Dist\Windows, Development only
	[string] $Development,             # alternate Development Windows directory
	[switch] $Headless,
	[string[]] $Only                    # tables to print; nothing is played
)
$root = Split-Path $PSScriptRoot -Parent
$folder = Join-Path $root "Saved\Player"

function Get-Number($Text) { $value = 0.0; if ([double]::TryParse("$Text", [Globalization.NumberStyles]::Float, [Globalization.CultureInfo]::InvariantCulture, [ref] $value)) { $value } else { 0.0 } }
function Get-Sum($Rows, $Name) { $sum = 0.0; foreach ($row in $Rows) { $sum += Get-Number $row.$Name }; $sum }
function Get-Mean($Rows, $Name) { $list = @($Rows | Where-Object { (Get-Number $_.$Name) -gt 0 }); if ($list.Count -eq 0) { 0 } else { (Get-Sum $list $Name) / $list.Count } }
function Get-Most($Rows, $Name) { $most = 0.0; foreach ($row in $Rows) { $most = [math]::Max($most, (Get-Number $row.$Name)) }; $most }

function Show-Page([string[]] $Tables) {
	$rows = @($Tables | Where-Object { Test-Path $_ } | ForEach-Object { Import-Csv $_ })
	if ($rows.Count -eq 0) { "No table was written."; return }
	"=== Each class"
	$rows | Where-Object what -eq 'run' | ForEach-Object {
		"{0,-12} {1,5} min  floor {2,3}  level {3,3}  deaths {4,3}  blows {5,4}  stuck {6,2}  damage/s {7,7}  foe lives {8,5} s  items {9,3}, best {10}  frame {11}/{12}/{13} ms  {14} MB  [{15}]" -f `
			$_.class, $_.minute, $_.floor, $_.level, $_.deaths, $_.blows, $_.stuck, $_.damage_s, $_.foe_life_s, $_.items, $_.best, $_.frame_ms, $_.frame_1pct_ms, $_.frame_worst_ms, $_.memory_mb, $_.end
		"             $($_.note)"
	}
	# A class without its last line has crashed or was stopped.
	$ended = @($rows | Where-Object what -eq 'run' | ForEach-Object class)
	$rows | Where-Object { $_.class -and $ended -notcontains $_.class } | Group-Object class | ForEach-Object { "$($_.Name): NO LAST LINE. It ended by a crash or was stopped; last seen on floor $($_.Group[-1].floor), seed $($_.Group[-1].seed)" }

	"=== Each floor, all classes together (time, blows and harm of one visit on average)"
	"{0,5} {1,6} {2,6} {3,7} {4,6} {5,6} {6,9} {7,7} {8,6} {9,6} {10,8}" -f 'floor', 'visits', 'died', 'seconds', 'blows', 'lives', 'damage/s', 'foe s', 'items', 'seen', 'frame ms'
	$rows | Where-Object what -eq 'floor' | Group-Object { [int] $_.floor } | Sort-Object { [int] $_.Name } | ForEach-Object {
		$n = $_.Count
		"{0,5} {1,6} {2,6} {3,7:0} {4,6:0.0} {5,6:0.00} {6,9:0} {7,7:0.0} {8,6:0.0} {9,6:0.00} {10,8:0.0}" -f $_.Name, $n, (Get-Sum $_.Group 'deaths'), ((Get-Sum $_.Group 'seconds') / $n), ((Get-Sum $_.Group 'blows') / $n),
			((Get-Sum $_.Group 'lives_lost') / $n), (Get-Mean $_.Group 'damage_s'), (Get-Mean $_.Group 'foe_life_s'), ((Get-Sum $_.Group 'items') / $n), (Get-Mean $_.Group 'seen'), (Get-Mean $_.Group 'frame_ms')
	}

	"=== Fell to"
	$fell = @($rows | Where-Object what -eq 'death' | Group-Object note | Sort-Object Count -Descending | Select-Object -First 8 | ForEach-Object { "$($_.Count)x $($_.Name -replace '^by ', '')" })
	if ($fell.Count) { $fell -join ', ' } else { "nobody" }

	"=== Memory"
	"most used {0:0} MB, most committed {1:0} MB, at the first floor {2:0} MB" -f (Get-Most $rows 'memory_mb'), (Get-Most $rows 'commit_mb'), (Get-Number (@($rows | Where-Object what -eq 'floor')[0].memory_mb))

	"=== Trouble (what, class, floor, seed, place, note)"
	$bad = @($rows | Where-Object { $_.what -cin 'STUCK', 'CARRIED', 'UNFINISHED', 'PAGE', 'LOAD', 'WALL', 'FOE', 'BROKEN', 'ERROR', 'warning' })
	if ($bad.Count -eq 0) { "none" }
	$bad | Group-Object what | Sort-Object Count -Descending | ForEach-Object {
		"-- $($_.Name): $($_.Count)"
		$_.Group | Select-Object -First 10 | ForEach-Object { $note = "$($_.note)"; if ($note.Length -gt 230) { $note = $note.Substring(0, 230) }; "   $($_.class) f$($_.floor) s$($_.seed) $($_.place): $note" }
		if ($_.Count -gt 10) { "   ... and $($_.Count - 10) more in the table" }
	}
	"=== Tables"
	$Tables
}

if ($Only) { Show-Page $Only; return }

$types = Get-Content -Raw -LiteralPath "$root\Source\Gloamdelve\GloamTypes.h"
$body = [regex]::Match($types, '(?s)enum\s+class\s+EGloamHeroClass\s*:\s*uint8\s*\{(.*?)\bCount\s+UMETA').Groups[1].Value
$all = @([regex]::Replace($body, '//[^\r\n]*', '') -split ',' | ForEach-Object { $_.Trim() } | Where-Object { $_ })
if (!$all.Count -or @($all | Where-Object { $_ -notmatch '^\w+$' }).Count) { throw 'Cannot read class names from GloamTypes.h' }
$list = @($Classes | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })
if ($list -contains "all") { $list = $all }
foreach ($one in $list) { if ($all -notcontains $one) { throw "No class called $one. There are: $($all -join ', ')" } }
$engine = "$HOME\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
if ($Development) {
	$Packaged = $true
	$Development = (Resolve-Path -LiteralPath $Development -ErrorAction Stop).Path
} elseif ($Packaged) {
	$Development = "$root\Dist\Windows"
}
if ($Packaged) { $engine = "$Development\Gloamdelve\Binaries\Win64\Gloamdelve.exe" }
if ($Extra -match '(?i)-UserDir=') { throw 'The test controls its own isolated save directory' }
if (-not (Test-Path $engine)) { throw "There is no $engine" }
if ($Size -notmatch '^\d+x\d+$') { throw 'Expected a resolution like 1280x720' }
$w, $h = $Size.Split('x')
New-Item -ItemType Directory -Force $folder | Out-Null
$env:UE_SKIP_UBT_SDK_SETUP = '1'        # as in run_tour.ps1
$dot = [Globalization.CultureInfo]::InvariantCulture
$start = Get-Date
$tables = @()
foreach ($class in $list) {
	if ($Total -gt 0 -and ((Get-Date) - $start).TotalMinutes + $Minutes -gt $Total) { "$class is left out: no time left"; continue }
	$began = Get-Date
	$log = Join-Path $folder "$($began.ToString('yyyyMMdd_HHmmss'))_$class.log"
	$play = "-GloamPlayer=$class -GloamPlayerFloors=$Floors -GloamPlayerMinutes=$($Minutes.ToString($dot)) -GloamPlayerFrom=$From -GloamPlayerSpeed=$($Speed.ToString($dot)) -GloamPlayerSkill=$Skill -GloamPlayerSeed=$Seed -GloamPlayerOut=`"$folder`""
	if ($FloorSeed -ne 0) { $play += " -GloamSeed=$FloorSeed" }
	$limit = [int] ($Minutes * 60 + 420)                # a first start may have to compile shaders
	$line = "`"$root\Gloamdelve.uproject`" /Game/Maps/L_Delve -game -unattended -RenderOffscreen -windowed -ForceRes -ResX=$w -ResY=$h -NoLiveCoding -AssetRegistryCacheRootFolder=`"$root\Intermediate`" -NoAssetRegistryCacheWrite $play $Extra -ExitTimeout=$limit -ModelContextProtocolPort=8017 -abslog=`"$log`" -ini:Engine:[DevOptions.Shaders]:WorkerProcessPriority=0,[DevOptions.Shaders]:PercentageUnusedShaderCompilingThreads=75"
	if ($Packaged) { $line = "-RenderOffscreen -windowed -ForceRes -ResX=$w -ResY=$h -unattended $play $Extra -abslog=`"$log`"" }
	$profile = Join-Path $folder ("QA_" + [Guid]::NewGuid().ToString('N'))
	New-Item -ItemType Directory -Path $profile -ErrorAction Stop | Out-Null
	$line += " -NoGamepad -Multiprocess -NoSplash -UserDir=`"$profile`""
	if ($Headless) { $line += ' -NoSound -NullRHI -GloamHeadlessPad -UseFixedTimeStep -FPS=30' }
	"--- $class from floor $From, $Floors floors or $Minutes minutes, speed $Speed, $(Get-Date -Format HH:mm)"
	$game = Start-Process $engine -ArgumentList $line -PassThru -WindowStyle Hidden
	$least = 999
	$why = ""
	while (-not $game.HasExited) {
		$free = (Get-CimInstance Win32_OperatingSystem).FreeVirtualMemory / 1MB
		if ($free -lt $least) { $least = $free }
		if ($free -lt 2.5) { $why = "STOPPED: memory nearly gone"; Stop-Process -Id $game.Id -Force; break }
		if (((Get-Date) - $began).TotalSeconds -gt $limit + 30) { $why = "STOPPED: over the time limit"; Stop-Process -Id $game.Id -Force; break }
		Start-Sleep -Milliseconds 2000
	}
	$game.WaitForExit(5000) | Out-Null
	"exit $($game.ExitCode) after $([math]::Round(((Get-Date) - $began).TotalMinutes, 1)) min, lowest free commit $([math]::Round($least, 1)) GB $why"
	$mine = Get-ChildItem $folder -Filter "*_${class}_*.csv" | Where-Object LastWriteTime -ge $began | Sort-Object LastWriteTime | Select-Object -Last 1
	if ($mine) { $tables += $mine.FullName } else { "NO TABLE: the player never began. See $log" }
	if ($why -or $game.ExitCode -ne 0) { Select-String -Path $log -Pattern 'Fatal error|Assertion failed|Unhandled Exception|EXCEPTION_ACCESS' -ErrorAction Ignore | Select-Object -First 5 | ForEach-Object { "   " + $_.Line } }
}
""
if ($tables.Count) { Show-Page $tables } else { "Nothing was played." }
