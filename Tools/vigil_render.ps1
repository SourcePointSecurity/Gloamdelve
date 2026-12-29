# Run Blender jobs in short, resumable ranges. Retain one gate slot for other art.
param([string[]]$Groups=@("aurora_pairs","reach_symbols","vigil_symbols","original","armour","part4"),[int]$Batch=300,[int]$Samples=20)
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
$catalogue=Get-Content Saved/symbol_sources.json -Raw|ConvertFrom-Json
foreach($group in $Groups){
    $count=$catalogue.$group.Count
    if(!$count -or $group -notmatch '^[a-z0-9_]+$'){throw "No geometry for $group"}
    for($first=0;$first -lt $count;$first+=$Batch){
        $end=[Math]::Min($count,$first+$Batch)
        $key="$($group)_$($first)_$($end)"
        $log="Saved/VigilHD_$key.log"
        if((Test-Path "Saved/hd_$key.txt") -and (Get-Content "Saved/hd_$key.txt").Count -eq ($end-$first)){
            "Already rendered $key"
            continue
        }
        "Rendering $key"
        python Tools/blender_gate.py --limit 6600 -- --python-exit-code 1 --python Tools/blender/vigil_symbols_hd.py -- --gpu --group $group --range $first $end --samples $Samples --resume *> $log
        if($LASTEXITCODE){Get-Content $log -Tail 7;throw "Blender failed $key ($LASTEXITCODE)"}
        Get-Content $log -Tail 5 | Select-String 'SYMBOL DONE'
    }
}
