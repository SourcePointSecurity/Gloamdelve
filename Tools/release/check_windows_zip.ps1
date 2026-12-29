# Check Windows' built-in archive readers against the exact local release.
# Read from the archive without unpacking another 15 GB copy to disk.
param(
 [Parameter(Mandatory=$true)][string]$ReleaseRoot,
 [switch]$CheckLargeFile
)
$ErrorActionPreference='Stop'
$base=(Resolve-Path -LiteralPath $ReleaseRoot).Path
$fn=Join-Path $base 'Gloamdelve-2.0-Windows-x64.zip'
$entries=& "$env:SystemRoot\System32\tar.exe" -tf $fn
if ($LASTEXITCODE -ne 0 -or $entries.Count -ne 7595) {throw 'Windows tar could not read the full release.'}
Write-Output ('Windows tar reports '+$entries.Count+' entries')
Add-Type -AssemblyName System.IO.Compression.FileSystem
$z=[System.IO.Compression.ZipFile]::OpenRead($fn)
try {
 $all=$z.Entries
 if ($all.Count -ne $entries.Count){throw 'Size mismatch'}
 $large=$z.GetEntry('Gloamdelve 2.0/Gloamdelve/Content/Paks/Gloamdelve-Windows.ucas')
 if ($null -eq $large -or $large.Length -lt 4GB){throw 'Game data missing'}
 $bad=$all|Where-Object {($_.FullName -notlike 'Gloamdelve 2.0/*') -or $_.FullName -match '(^|/)(\.\.?|[. ]+|con|prn|aux|nul|com\d|lpt\d)([./]|$)|[\x00-\x1F\\:*?"<>|]|[ .](/|$)' }
 if ($bad){throw 'Unsupported Windows paths'}
 $distinct=($all.FullName|Sort-Object -Unique).Count
 if($distinct -ne $all.Count){throw 'File name case collision'}
 $max=($all|ForEach-Object {$_.FullName.Length}|Measure-Object -Maximum).Maximum
 Write-Output ('Windows .NET sees '+$large.Length+' bytes of game data. Longest entry '+$max+' characters.')
 $checks=@('Gloamdelve.exe','WHAT''S NEW.html','FIELD_GUIDE.html','HOW TO PLAY.html','BESTIARY.html','ATLAS.html','RELEASE NOTES.txt','Gloamdelve/Binaries/Win64/Gloamdelve-Win64-Shipping.exe','Gloamdelve/Content/Splash/Splash.bmp','Engine/Extras/Redist/en-us/vc_redist.x64.exe')
 if ($CheckLargeFile) { $checks += 'Gloamdelve/Content/Paks/Gloamdelve-Windows.ucas' }
 foreach($file in $checks){
  $entry=$z.GetEntry('Gloamdelve 2.0/'+$file)
  if(!$entry){throw $file}
  $stream=$entry.Open()
  try {
    $actual=(Get-FileHash -Algorithm SHA256 -InputStream $stream).Hash
    $raw=(Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $base $entry.FullName)).Hash
    if($raw -ne $actual){throw $file}
    Write-Output ('PASS '+$file)
  }finally{ $stream.Dispose() }
 }
} finally { $z.Dispose() }
Write-Output 'Verified with two Windows readers'
