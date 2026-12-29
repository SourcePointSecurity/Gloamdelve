# Runs one Unreal command line job at a time on this project, and only while there is memory for it.
# Example: & C:\Games\Gloamdelve\Tools\unreal_gate.ps1 -Script C:\Games\Gloamdelve\Tools\ue_import.py -Log C:\path\out.log
# Stops only the process it started. Exit code: that of Unreal, 90 = no turn or no memory within the wait, 91 = stopped for memory or time.
param([Parameter(Mandatory)] [string] $Script, [Parameter(Mandatory)] [string] $Log, [int] $Limit = 900, [int] $Wait = 540, [string] $More = "")
$root = Split-Path $PSScriptRoot -Parent
$gate = New-Object System.Threading.Mutex($false, ("Local\GloamdelveUnrealGate_" + ($root -replace '\W', '_')))
$mine = $false
$end = (Get-Date).AddSeconds($Wait)
try {
	try { $mine = $gate.WaitOne([TimeSpan]::FromSeconds($Wait)) } catch [System.Threading.AbandonedMutexException] { $mine = $true }
	if (-not $mine) { "no turn within $Wait s"; exit 90 }
	while ((Get-CimInstance Win32_OperatingSystem).FreeVirtualMemory / 1MB -lt 7) { if ((Get-Date) -gt $end) { "less than 7 GB free, not started"; exit 90 }; Start-Sleep 5 }
	# Unreal parses backslashes in -script as escapes, including the start of ue_bodies.py.
	$Script = $Script.Replace('\', '/')
	$line = "`"$root\Gloamdelve.uproject`" -run=pythonscript -script=`"$Script`" -AgentMode -unattended -nosplash -ModelContextProtocolPort=8017 -abslog=`"$Log`" " +
		"-ini:Engine:[DevOptions.Shaders]:NumUnusedShaderCompilingThreads=$([Math]::Max(1, [Environment]::ProcessorCount - 2)) $More"
	$job = Start-Process "$HOME\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList $line -PassThru -WindowStyle Hidden
	$null = $job.Handle
	$began = Get-Date
	while (-not $job.HasExited) {
		$free = (Get-CimInstance Win32_OperatingSystem).FreeVirtualMemory / 1MB
		if ($free -lt 2 -or ((Get-Date) - $began).TotalSeconds -gt $Limit) { taskkill /T /F /PID $job.Id | Out-Null; "stopped: free $([math]::Round($free,1)) GB after $([math]::Round(((Get-Date) - $began).TotalSeconds)) s"; exit 91 }
		Start-Sleep 2
	}
	"exit $($job.ExitCode) after $([math]::Round(((Get-Date) - $began).TotalSeconds)) s"
	exit $job.ExitCode
}
finally { if ($mine) { $gate.ReleaseMutex() } }
