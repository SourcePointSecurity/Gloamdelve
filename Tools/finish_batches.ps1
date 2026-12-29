# Read the approved source pairs in the same order as the editor exporter.
# Stop if a required pair was not exported, so partial jobs cannot replace existing assets.
param([int]$Threads=5,[int]$Batch=100)
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
$keys=Get-Content Saved/vigil_hires.txt
$measured=Get-Content Saved/VigilBakeApproved.txt
for($i=0;$i -lt $keys.Count;$i+=$Batch){
    $end=[Math]::Min($keys.Count,$i+$Batch)
    $tag="VigilFinish_$($i)_$end"
    $jobs=$keys[$i..($end-1)]|Where-Object {$_ -notin $measured}
    if(!$jobs){continue}
    $list="Saved/$tag.txt"
    $log="Saved/$tag.log"
    $jobs|Set-Content -Encoding Ascii $list
    $missing=@($jobs|Where-Object {-not (Test-Path -LiteralPath "Saved/GloamFinish2K/$_.finish")})
    if($missing.Count){throw "$($missing.Count) source pairs incomplete, first $($missing[0])"}
    "Bake $tag"
    & "$PSScriptRoot/finish_bake.ps1" -List $list -Threads $Threads *> $log
    if($LASTEXITCODE){throw "Baker failed $tag"}
    python Tools/finish_review.py $log --list $list --write "Saved/$($tag)_approved.txt" *> "Saved/$($tag)_review.log"
    Get-Content "Saved/$($tag)_review.log" -Tail 1
}
