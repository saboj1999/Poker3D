
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$dest=Join-Path (Split-Path $PSScriptRoot -Parent) 'assets/textures'
function Brush([string]$hex) { [Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml($hex)) }
function Pen([string]$hex,[float]$w) { [Drawing.Pen]::new([Drawing.ColorTranslator]::FromHtml($hex),$w) }
function Shape($g,[string]$type,[float]$x,[float]$y,[float]$scale,$fill) {
 $g.Save() | ForEach-Object {
  $state=$_
  try {
   $g.TranslateTransform($x,$y);$g.ScaleTransform($scale,$scale)
   $p=[Drawing.Drawing2D.GraphicsPath]::new()
   try {
   if($type -eq 'heart'){
    $p.StartFigure(); $p.AddBezier(0,30,-10,19,-39,0,-33,-17);$p.AddBezier(-33,-17,-28,-33,-10,-35,0,-18)
    $p.AddBezier(0,-18,10,-35,28,-33,33,-17);$p.AddBezier(33,-17,39,0,10,19,0,30)
   } else {
    $p.StartFigure();$p.AddBezier(0,-33,-11,-22,-34,-5,-34,8);$p.AddBezier(-34,8,-34,24,-13,27,-4,14)
    $p.AddBezier(-4,14,-6,23,-10,32,-15,34);$p.AddLine(-15,34,15,34)
    $p.AddBezier(15,34,10,32,6,23,4,14);$p.AddBezier(4,14,13,27,34,24,34,8)
    $p.AddBezier(34,8,34,-5,11,-22,0,-33)
   }
   $p.CloseFigure();$g.FillPath($fill,$p)
   } finally {$p.Dispose()}
  } finally {$g.Restore($state)}
 }
}
function Face([string]$type) {
 $b=[Drawing.Bitmap]::new(512,720);$g=[Drawing.Graphics]::FromImage($b)
 $ink=Brush $(if($type -eq 'heart'){'#A32A36'}else{'#18232C'})
 $gold=Pen '#B69662' 2
 $font=[Drawing.Font]::new('Georgia',72,[Drawing.FontStyle]::Bold,[Drawing.GraphicsUnit]::Pixel)
 try {
  $g.SmoothingMode='AntiAlias';$g.TextRenderingHint='AntiAliasGridFit'
  $g.Clear([Drawing.ColorTranslator]::FromHtml('#F6F0DD'))
  $g.DrawRectangle($gold,22,22,467,675)
  $g.DrawRectangle($gold,111,120,290,480)
  $g.DrawString('A',$font,$ink,28,28); Shape $g $type 65 126 .44 $ink
  $state=$g.Save();$g.TranslateTransform(512,720);$g.RotateTransform(180)
  $g.DrawString('A',$font,$ink,28,28); Shape $g $type 65 126 .44 $ink
  $g.Restore($state)
  $g.DrawEllipse($gold,154,258,204,204);$g.DrawEllipse($gold,168,272,176,176)
  Shape $g $type 256 360 2.15 $ink
  $b.Save((Join-Path $dest "poker3d-card-ace-$type.png"),[Drawing.Imaging.ImageFormat]::Png)
 } finally { $font.Dispose();$gold.Dispose();$ink.Dispose();$g.Dispose();$b.Dispose() }
}
Face 'spade'; Face 'heart'
$b=[Drawing.Bitmap]::new(512,720);$g=[Drawing.Graphics]::FromImage($b)
$wine=Brush '#3C1A2D';$gold=Pen '#DFC188' 3;$minor=Pen '#734454' 2;$cream=Brush '#DFC188';$goldFill=Brush '#C39A62'
try {
 $g.SmoothingMode='AntiAlias'
 $g.Clear([Drawing.ColorTranslator]::FromHtml('#F6F0DD'))
 $g.FillRectangle($wine,16,16,480,688)
 $g.SetClip([Drawing.Rectangle]::new(39,39,434,642))
 for($y=-40;$y -lt 760;$y+=48) {
   for($x=-60;$x -lt 552;$x+=48){
    $pts=[Drawing.PointF[]]@([Drawing.PointF]::new($x,$y-24),[Drawing.PointF]::new($x+24,$y),[Drawing.PointF]::new($x,$y+24),[Drawing.PointF]::new($x-24,$y))
    $g.DrawPolygon($minor,$pts)
   }
 }
 $g.ResetClip()
 $g.DrawRectangle($gold,28,28,456,664);$g.DrawRectangle($gold,37,37,438,646)
 $g.FillEllipse($wine,168,272,176,176);$g.DrawEllipse($gold,168,272,176,176);$g.DrawEllipse($minor,179,283,154,154)
 Shape $g 'spade' 256 351 1.32 $cream
 foreach($x in 62,450){foreach($y in 62,658){$g.FillEllipse($goldFill,$x-5,$y-5,10,10)}}
 $b.Save((Join-Path $dest 'poker3d-card-back.png'),[Drawing.Imaging.ImageFormat]::Png)
} finally {$gold.Dispose();$minor.Dispose();$cream.Dispose();$goldFill.Dispose();$wine.Dispose();$g.Dispose();$b.Dispose()}
'Original card textures generated.'
