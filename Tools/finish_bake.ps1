# Launch the native mesh baker built by Tools\finish_build.cmd.
param([string]$List="Saved/vigil_hires.txt",[string]$Source="Saved/GloamFinish2K",[string]$Destination="Art/Finish2K",
      [int]$Resolution=2048,[int]$Samples=4,[int]$Threads=4,[double]$Cage=1,[switch]$Resume)
$ErrorActionPreference='Stop'
$here=Split-Path $PSScriptRoot -Parent
Push-Location $here
$oldPath=$env:Path
try{
    $env:Path="$HOME\Epic Games\UE_5.9\Engine\Binaries\Win64;$oldPath"
    $mode=if($Resume){'resume'}else{'replace'}
    & "$here\Saved\FinishBake.exe" $List $Source $Destination $Resolution $Samples $Threads $Cage $mode
    if($LASTEXITCODE -ne 0){throw "Finish bake failed $LASTEXITCODE"}
}finally{
    $env:Path=$oldPath
    Pop-Location
}
