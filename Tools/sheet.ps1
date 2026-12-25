# Puts tour pictures side by side. Example: sheet.ps1 -Match 'l\d_' -Out C:\path\look.jpg
param([Parameter(Mandatory)] [string] $Match, [Parameter(Mandatory)] [string] $Out, [string] $From = (Join-Path (Split-Path $PSScriptRoot -Parent) "Saved\Tour"), [int] $Hours = 1)
Add-Type -AssemblyName System.Drawing
$f = @(Get-ChildItem $From -Filter *.png | Where-Object { $_.Name -match "^$Match" -and $_.LastWriteTime -gt (Get-Date).AddHours(-$Hours) } | Sort-Object Name)
if (-not $f) { "no pictures"; exit 1 }
$cols = 3; $w = 800; $h = 450
$b = New-Object Drawing.Bitmap ($cols*$w), ([int]([math]::Ceiling($f.Count/$cols)*$h)); $gr = [Drawing.Graphics]::FromImage($b); $gr.InterpolationMode = 'HighQualityBicubic'
$font = New-Object Drawing.Font 'Arial', 16
for ($i = 0; $i -lt $f.Count; $i++) { $im = [Drawing.Image]::FromFile($f[$i].FullName); $x = ($i % $cols)*$w; $y = [math]::Floor($i/$cols)*$h; $gr.DrawImage($im,$x,$y,$w,$h); $gr.DrawString($f[$i].BaseName,$font,[Drawing.Brushes]::Yellow,$x+250,$y+4); $im.Dispose() }
$b.Save($Out, [Drawing.Imaging.ImageFormat]::Jpeg); $gr.Dispose(); $b.Dispose(); "$Out : $($f.Count) pictures"
