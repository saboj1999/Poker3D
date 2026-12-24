param([string]$OutputDir = (Join-Path $PSScriptRoot '../assets/textures'))
$ErrorActionPreference='Stop'
$dir = [IO.Path]::GetFullPath($OutputDir)
New-Item -ItemType Directory -Path $dir -Force|Out-Null
Add-Type -AssemblyName System.Drawing
function C($hex){[Drawing.ColorTranslator]::FromHtml($hex)}
function Ink($hex){[Drawing.SolidBrush]::new((C $hex))}
function RoundRect($x,$y,$w,$h,$r){
 $p=[Drawing.Drawing2D.GraphicsPath]::new();$d=2*$r
 $p.AddArc($x,$y,$d,$d,180,90);$p.AddArc($x+$w-$d,$y,$d,$d,270,90)
 $p.AddArc($x+$w-$d,$y+$h-$d,$d,$d,0,90);$p.AddArc($x,$y+$h-$d,$d,$d,90,90)
 $p.CloseFigure();$p
}
function Rect($g,$hex,$x,$y,$w,$h,$r){
 $p=RoundRect $x $y $w $h $r;$b=Ink $hex;$g.FillPath($b,$p);$p.Dispose();$b.Dispose()
}
function Oval($g,$hex,$x,$y,$w,$h){
 $b=Ink $hex;$g.FillEllipse($b,[single]$x,[single]$y,[single]$w,[single]$h);$b.Dispose()
}
function Line($g,$hex,$w,$x,$y,$x2,$y2){
 $p=[Drawing.Pen]::new((C $hex),[single]$w)
 $p.StartCap=[Drawing.Drawing2D.LineCap]::Round;$p.EndCap=$p.StartCap
 $g.DrawLine($p,[single]$x,[single]$y,[single]$x2,[single]$y2);$p.Dispose()
}
foreach($kind in 'cash','chips'){
 $large=[Drawing.Bitmap]::new(256,256,[Drawing.Imaging.PixelFormat]::Format32bppArgb)
 $g=[Drawing.Graphics]::FromImage($large)
 $g.SmoothingMode=[Drawing.Drawing2D.SmoothingMode]::AntiAlias;$g.ScaleTransform(4,4)
 if($kind -eq 'cash'){
  $g.TranslateTransform(32,32);$g.RotateTransform(-11);$g.TranslateTransform(-32,-32)
  Rect $g '#0D322A' 7 18 52 32 7
  Rect $g '#227450' 7 14 52 32 7
  Rect $g '#A6EF99' 10 16 46 26 5
  Rect $g '#48AD6A' 13 19 40 20 4
  Oval $g '#C8F8B5' 25 20 15 18
  Line $g '#207453' 2 32.5 23 32.5 35
  Line $g '#207453' 2 29.5 26 35 26
  Line $g '#207453' 2 29.5 32 35 32
  Line $g '#D0F6AA' 2 17 28 21 28
  Line $g '#D0F6AA' 2 44 30 49 30
 }else{
  for($i=2;$i -ge 0;$i--){
   $y=12+9*$i
   Oval $g '#461E2D' 7 ($y+6) 50 23
   Oval $g '#B63D51' 8 ($y+4) 48 21
   Line $g '#FFE3BD' 2 16 ($y+16) 17 ($y+19)
   Line $g '#FFE3BD' 2 34 ($y+19) 34 ($y+23)
   Line $g '#FFE3BD' 2 50 ($y+16) 49 ($y+19)
   Oval $g '#F47173' 8 $y 48 19
   Oval $g '#FFE4BB' 16 ($y+3) 32 13
   Oval $g '#B4384F' 19 ($y+5) 26 9
   Line $g '#F9B588' 2 28 ($y+9) 36 ($y+9)
  }
 }
 $g.Dispose()
 $small=[Drawing.Bitmap]::new(64,64,[Drawing.Imaging.PixelFormat]::Format32bppArgb)
 $sg=[Drawing.Graphics]::FromImage($small);$sg.CompositingMode=[Drawing.Drawing2D.CompositingMode]::SourceCopy
 $sg.InterpolationMode=[Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
 $sg.DrawImage($large,0,0,64,64);$sg.Dispose();$large.Dispose()
 $file=Join-Path $dir "hud-$kind.png";$small.Save($file,[Drawing.Imaging.ImageFormat]::Png);$small.Dispose()
 $check=[Drawing.Bitmap]::new($file); if($check.Width -ne 64 -or $check.GetPixel(0,0).A -ne 0 -or $check.GetPixel(32,28).A -lt 200){throw "Bad icon $file"};$check.Dispose()
 Get-FileHash -LiteralPath $file|ForEach-Object{"$($_.Hash) $file"}
}