param([string]$OutFile=(Join-Path $PSScriptRoot '..\assets\textures\hud-pause-v010.png'))
Add-Type -AssemblyName System.Drawing
$img=[Drawing.Bitmap]::new(1024,640,[Drawing.Imaging.PixelFormat]::Format32bppArgb)
$g=[Drawing.Graphics]::FromImage($img)
$g.Clear([Drawing.Color]::Transparent)
$g.SmoothingMode=[Drawing.Drawing2D.SmoothingMode]::AntiAlias
$g.TextRenderingHint=[Drawing.Text.TextRenderingHint]::AntiAliasGridFit
function Color([string]$hex){[Drawing.ColorTranslator]::FromHtml($hex)}
function Round([float]$x,[float]$y,[float]$w,[float]$h,[float]$r,[string]$fill,[string]$edge,[float]$width=1){
 $p=[Drawing.Drawing2D.GraphicsPath]::new();$n=2*$r
 $p.AddArc($x,$y,$n,$n,180,90);$p.AddArc(($x+$w-$n),$y,$n,$n,270,90)
 $p.AddArc(($x+$w-$n),($y+$h-$n),$n,$n,0,90);$p.AddArc($x,($y+$h-$n),$n,$n,90,90);$p.CloseFigure()
 $b=[Drawing.SolidBrush]::new((Color $fill));$pen=[Drawing.Pen]::new((Color $edge),$width)
 try{$g.FillPath($b,$p);$g.DrawPath($pen,$p)}finally{$pen.Dispose();$b.Dispose();$p.Dispose()}
}
function Text([string]$str,[float]$x,[float]$y,[float]$w,[float]$h,
              [float]$px,[string]$family,[string]$ink,[bool]$centered=$false){
 $style=[Drawing.FontStyle]::Regular
 $font=[Drawing.Font]::new($family,$px,$style,[Drawing.GraphicsUnit]::Pixel)
 $b=[Drawing.SolidBrush]::new((Color $ink))
 $sf=[Drawing.StringFormat]::new([Drawing.StringFormat]::GenericTypographic)
 $sf.LineAlignment=[Drawing.StringAlignment]::Center
 if($centered){$sf.Alignment=[Drawing.StringAlignment]::Center}
 try{$g.DrawString($str,$font,$b,[Drawing.RectangleF]::new($x,$y,$w,$h),$sf)}
 finally{$sf.Dispose();$b.Dispose();$font.Dispose()}
}
Round 2 2 75 75 14 '#201e1a' '#504634'
Round 98 2 75 75 11 '#2d2924' '#5b503d'
Round 194 2 75 75 10 '#d8b77e' '#ebca91'
Round 199 7 65 65 4 '#d8b77e' '#765b37'
Round 290 2 75 75 13 '#2a251f' '#5b4c36'
Round 386 2 75 75 11 '#272522' '#4c4439'
$line=[Drawing.SolidBrush]::new((Color '#615444'));$g.FillRectangle($line,484,0,16,16);$line.Dispose()
Text 'WHITE HOUSE' 0 96 440 27 16 'Segoe UI Semibold' '#ddba7e'
Text 'Game menu' 0 130 440 57 38 'Segoe UI Semibold' '#fff7e9'
Text 'Other players remain in the game.' 0 192 440 30 18 'Segoe UI' '#bcb3a6'
Text 'Esc  Resume' 0 435 440 30 17 'Segoe UI' '#c2b8a9' $true
Text 'Steam Overlay is unavailable.' 0 477 440 34 22 'Segoe UI Semibold' '#f37e7e'
Text 'Enable it to invite friends.' 0 515 440 30 19 'Segoe UI' '#bfb5a5'
Text 'Settings' 0 558 440 41 25 'Segoe UI Semibold' '#948b7e' $true
$names=@('Resume','Leave to title','Exit game','Invite Steam friends')
for($i=0;$i -lt $names.Count;++$i){
 $y=229+49*$i
 Text $names[$i] 0 $y 440 41 25 'Segoe UI Semibold' '#fff7e9' $true
 Text $names[$i] 488 $y 440 41 25 'Segoe UI Semibold' '#201a13' $true
}
try{$img.Save([IO.Path]::GetFullPath($OutFile),[Drawing.Imaging.ImageFormat]::Png)}finally{$g.Dispose();$img.Dispose()}
