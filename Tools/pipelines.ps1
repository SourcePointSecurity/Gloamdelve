# Records the graphics card's pipelines in the packaged game and turns them into the file the next package is built with.
#   1. Tools\package.ps1 -Config Development -Pipelines        (no editor and no game may be open)
#   2. Tools\pipelines.ps1                                     (plays about 12 minutes off screen, then writes Build\Windows\PipelineCaches\Gloamdelve_PCD3D_SM6.spc)
#   3. git add -f Build\Windows\PipelineCaches                 (Build is left out of git otherwise)
#   4. Tools\package.ps1 -Config Shipping                      (its log says "Running UShaderPipelineCacheToolsCommandlet", and
#      Saved\Cooked\Windows\Gloamdelve\Content\PipelineCaches\Windows\Gloamdelve_PCD3D_SM6.stable.upipelinecache is there)
# Steps 1 and 2 belong together: a recording can be read only with the shader names of the package it was made in. The result fits later packages
# too, until many materials or the engine change; then do it again. The engine asks for most pipelines by itself (precaching). This adds those it
# misses, mostly the menus' and those of whole-screen passes, and makes them at the start.
#   -Convert: no playing, only step 2's second half, for a recording that is there already.
param([int] $Limit = 1500, [switch] $Convert)
$root = Split-Path $PSScriptRoot -Parent
$editor = "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$keys = "$root\Saved\Cooked\Windows\Gloamdelve\Metadata\PipelineCaches"
$made = "$root\Dist\Windows\Gloamdelve\Saved\CollectedPSOs"
$out = "$root\Build\Windows\PipelineCaches\Gloamdelve_PCD3D_SM6.spc"
$log = "$root\Saved\pipelines.log"
if (-not (Test-Path "$keys\*PCD3D_SM6.shk")) { throw "No shader names in $keys. Package with -Pipelines first." }
$born = (Get-ChildItem "$keys\*PCD3D_SM6.shk" | Sort-Object LastWriteTime | Select-Object -First 1).LastWriteTime
if (-not $Convert) { & "$PSScriptRoot\run_tour.ps1" -Tour pipelines_record -Limit $Limit -Packaged -Extra "-GloamAuto=8 -GloamSeed=1234 -logpso" }
$new = @(Get-ChildItem "$made\*.rec.upipelinecache" -ErrorAction Ignore | Where-Object LastWriteTime -gt $born)
if ($new.Count -eq 0) { throw "No recording in $made that is newer than the package. Did the tour reach its last lines? See Saved\Tour\packaged_pipelines_record.log" }
"recordings: $($new.Name -join ', ')"
New-Item -ItemType Directory -Force (Split-Path $out) | Out-Null
$before = if (Test-Path $out) { (Get-Item $out).LastWriteTime } else { [datetime]::MinValue }
$line = @("$root\Gloamdelve.uproject", "-run=ShaderPipelineCacheTools", "Expand") + $new.FullName + @("$keys\*PCD3D_SM6.shk", $out, "-unattended", "-nullrhi", "-abslog=$log")
& $editor @line | Out-Null
Select-String -Path $log -Pattern 'LogShaderPipelineCacheTools' | Select-Object -ExpandProperty Line -Last 12
if (-not (Test-Path $out) -or (Get-Item $out).LastWriteTime -le $before) { throw "Nothing was written. See $log" }
"wrote $out, $([math]::Round((Get-Item $out).Length / 1KB)) KB. Next: git add -f Build\Windows\PipelineCaches, then Tools\package.ps1 -Config Shipping"
