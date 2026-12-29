# Compose the native Windows splash and two independently sampled Slate layers.
# The source painting stays intact. Text is set as outlines at 4x the display size.
using namespace System.Drawing
using namespace System.Drawing.Drawing2D
using namespace System.Drawing.Imaging
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$root = (Resolve-Path -LiteralPath (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent)).Path
$art = Join-Path $root 'Art\Export'
$splashDir = Join-Path $root 'Content\Splash'
function New-TitlePainter([Bitmap]$bitmap){
    $g = [Graphics]::FromImage($bitmap)
    $g.SmoothingMode = [SmoothingMode]::AntiAlias
    $g.InterpolationMode = [InterpolationMode]::HighQualityBicubic
    $g.PixelOffsetMode = [PixelOffsetMode]::HighQuality
    $g.CompositingQuality = [CompositingQuality]::HighQuality
    return $g
}
function Add-TitleLetters([Graphics]$g,[string]$word,[string]$font,[float]$size,[float]$width,[float]$centre,[float]$height,[Brush]$fill) {
    $family = [FontFamily]::new($font)
    $format = [StringFormat]::GenericTypographic
    $shapes = @()
    $wordsWidth = 0
    foreach($letter in $word.ToCharArray()){
        $path = [GraphicsPath]::new()
        $path.AddString([string]$letter,$family,0,$size,[PointF]::new(0,0),$format)
        $wordsWidth += $path.GetBounds().Width
        $shapes += $path
    }
    $spacer = ($width - $wordsWidth) / ($shapes.Length - 1)
    $x = $centre - $width*0.5
    $ty = $height - $shapes[0].GetBounds().Top
    foreach($shape in $shapes){
        $bounds = $shape.GetBounds()
        $transform = [Matrix]::new()
        $transform.Translate($x - $bounds.Left,$ty)
        $shape.Transform($transform)
        $g.FillPath($fill,$shape)
        $x += $bounds.Width + $spacer
        $transform.Dispose()
        $shape.Dispose()
    }
    $family.Dispose()
    $format.Dispose()
}
function Add-StarMark([Graphics]$g,[float]$x,[float]$y,[float]$r,[Brush]$b) {
    $points = [PointF[]]@([PointF]::new($x,$y-$r),[PointF]::new(($x+$r*.26),($y-$r*.23)),[PointF]::new(($x+$r*.72),$y),[PointF]::new(($x+$r*.26),($y+$r*.23)),[PointF]::new($x,($y+$r)),[PointF]::new(($x-$r*.26),($y+$r*.23)),[PointF]::new(($x-$r*.72),$y),[PointF]::new(($x-$r*.26),($y-$r*.23)))
    $g.FillPolygon($b,$points)
}
$painting = [Image]::FromFile((Join-Path $root 'Art\DrownedObservatory.png'))
$sea = [Bitmap]::new(2048,1152,[PixelFormat]::Format32bppArgb)
$g = New-TitlePainter $sea
$g.Clear([Color]::FromArgb(6,14,20))
$edge = [ImageAttributes]::new()
$edge.SetWrapMode([WrapMode]::TileFlipXY)
$g.DrawImage($painting,[Rectangle]::new(0,0,2048,1152),0,0,$painting.Width,$painting.Height,[GraphicsUnit]::Pixel,$edge)
$edge.Dispose()
$painting.Dispose()
$g.Dispose()
$sea.Save((Join-Path $art 'T_Observatory.png'),[ImageFormat]::Png)

$mark = [Bitmap]::new(3584,1152,[PixelFormat]::Format32bppArgb)
$g = New-TitlePainter $mark
$g.ScaleTransform(4,4)
$gold = [SolidBrush]::new([Color]::FromArgb(247,201,131))
$pale = [SolidBrush]::new([Color]::FromArgb(255,245,213))
$hair = [Pen]::new([Color]::FromArgb(226,221,179,112),1.55)
$thin = [Pen]::new([Color]::FromArgb(183,207,171,110),1.1)
$g.DrawEllipse($hair,414,19,68,68)
$g.DrawArc($thin,404,9,88,88,208,124)
$g.DrawArc($thin,404,9,88,88,28,124)
$g.TranslateTransform(448,53)
$g.RotateTransform(-26)
$g.DrawEllipse($hair,-57,-14,114,28)
$g.FillEllipse($gold,38,-14,9,9)
$g.RotateTransform(26)
$g.TranslateTransform(-448,-53)
Add-StarMark $g 448 53 32 $pale
foreach($s in @(-1,1)){
    $g.DrawLine($thin,($s*77+448),53,($s*277+448),53)
    Add-StarMark $g ($s*74+448) 53 7 $gold
    $g.DrawLine($hair,($s*24+448),239,($s*303+448),239)
    $g.DrawLine($thin,($s*82+448),244,($s*258+448),244)
    Add-StarMark $g ($s*306+448) 239 5 $gold
}
Add-StarMark $g 448 239 12 $pale
$type = [LinearGradientBrush]::new([PointF]::new(0,126),[PointF]::new(0,226),[Color]::FromArgb(255,249,222),[Color]::FromArgb(210,151,82))
$type.WrapMode = [WrapMode]::TileFlipY
Add-TitleLetters $g 'GLOAMDELVE' 'Georgia' 95 852 448 126 $type
$type.Dispose()
$g.Dispose()
$mark.Save((Join-Path $art 'T_ObservatoryMark.png'),[ImageFormat]::Png)
$bmp = [Bitmap]::new(1920,1080,[PixelFormat]::Format24bppRgb)
$g = New-TitlePainter $bmp
$g.DrawImage($sea,0,0,1920,1080)
$g.DrawImage($mark,67,390,756,243)
Add-TitleLetters $g 'LOADING' 'Georgia' 20 147 445 650 $gold
$g.Dispose()
$bmp.Save((Join-Path $splashDir 'Splash.bmp'),[ImageFormat]::Bmp)
$bmp.Save((Join-Path $root 'Saved\VigilSplash.png'),[ImageFormat]::Png)
$bmp.Dispose()
$sea.Dispose()
$mark.Dispose()
$gold.Dispose()
$pale.Dispose()
$hair.Dispose()
$thin.Dispose()
Write-Output 'Created the 1920 by 1080 Windows splash and full-resolution title artwork.'
