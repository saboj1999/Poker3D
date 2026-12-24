$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$root=Split-Path $PSScriptRoot -Parent
$dest=Join-Path $root 'assets/textures'
$cw=152;$ch=212;$w=2048;$h=1024
$bitmap=[Drawing.Bitmap]::new($w,$h);$g=[Drawing.Graphics]::FromImage($bitmap)
$cream=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(248,241,223))
$ink=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(29,31,34))
$red=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(153,37,53))
$gold=[Drawing.Pen]::new([Drawing.Color]::FromArgb(173,142,94),1)
$font=[Drawing.Font]::new('Georgia',27,[Drawing.FontStyle]::Bold,[Drawing.GraphicsUnit]::Pixel)
$pipfont=[Drawing.Font]::new('Segoe UI Symbol',20,[Drawing.FontStyle]::Regular,[Drawing.GraphicsUnit]::Pixel)
$big=[Drawing.Font]::new('Segoe UI Symbol',64,[Drawing.FontStyle]::Regular,[Drawing.GraphicsUnit]::Pixel)
$mini=[Drawing.Font]::new('Segoe UI Symbol',32,[Drawing.FontStyle]::Regular,[Drawing.GraphicsUnit]::Pixel)
$center=[Drawing.StringFormat]::new();$center.Alignment='Center';$center.LineAlignment='Center'
# Same suit order as the game codec: clubs, diamonds, hearts, spades.
$suits=@([char]0x2663,[char]0x2666,[char]0x2665,[char]0x2660)
$ranks=@('2','3','4','5','6','7','8','9','10','J','Q','K','A')
try {
 $g.SmoothingMode='AntiAlias';$g.TextRenderingHint='AntiAliasGridFit';$g.Clear($cream.Color)
 for($suit=0;$suit -lt 4;$suit++) {
  $brush=if($suit -eq 1 -or $suit -eq 2){$red}else{$ink}
  $pip=[string]$suits[$suit]
  for($rank=0;$rank -lt 13;$rank++){
   $state=$g.Save()
   try {
    $g.TranslateTransform($rank*$cw,$suit*$ch)
    $g.DrawRectangle($gold,7,7,$cw-14,$ch-14)
    $g.DrawString($ranks[$rank],$font,$brush,9,8)
    $g.DrawString($pip,$pipfont,$brush,13,36)
    $rotate=$g.Save()
    $g.TranslateTransform($cw,$ch);$g.RotateTransform(180)
    $g.DrawString($ranks[$rank],$font,$brush,9,8)
    $g.DrawString($pip,$pipfont,$brush,13,36)
    $g.Restore($rotate)
    if($rank -ge 9){
     $g.DrawEllipse($gold,38,66,76,76)
     if($rank -lt 12){$g.DrawString($ranks[$rank],$font,$brush,[Drawing.RectangleF]::new(36,82,80,41),$center)
      $g.DrawString($pip,$pipfont,$brush,[Drawing.RectangleF]::new(36,104,80,29),$center)}
     else{$g.DrawString($pip,$big,$brush,[Drawing.RectangleF]::new(32,58,88,84),$center)}
    }else{
     $number=$rank+2
     $positions=[Collections.Generic.List[Drawing.PointF]]::new()
     if($number -le 3){
      $positions.Add([Drawing.PointF]::new(76,71));$positions.Add([Drawing.PointF]::new(76,141))
      if($number -eq 3){$positions.Add([Drawing.PointF]::new(76,106))}
     } else {
      $ys=if($number -le 5){@(66,146)}elseif($number -le 8){@(59,106,153)}else{@(54,88,123,157)}
      foreach($py in $ys){foreach($px in 52,100){$positions.Add([Drawing.PointF]::new($px,$py))}}
      if($number -in 5,7,9){$positions.Add([Drawing.PointF]::new(76,$(if($number -eq 7){82}else{106})))}
      if($number -in 8,10){$positions.Add([Drawing.PointF]::new(76,77));$positions.Add([Drawing.PointF]::new(76,135))}
     }
     foreach($pos in $positions){$g.DrawString($pip,$mini,$brush,[Drawing.RectangleF]::new($pos.X-17,$pos.Y-17,34,34),$center)}
    }
   }finally{$g.Restore($state)}
  }
 }
 # Three marked chips/plaques in an otherwise unused strip of the same atlas.
 $labels=@('D','SB','BB')
  $badges=@('#E6D1A7','#28557F','#8C2935')
 $badgeType=[Drawing.Font]::new('Arial',40,[Drawing.FontStyle]::Bold,[Drawing.GraphicsUnit]::Pixel)
 for($i=0;$i -lt 3;$i++){
  $x=$i*128; $col=[Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml($badges[$i]))
  try {$g.FillRectangle($col,$x,864,128,128);$g.DrawEllipse($gold,$x+7,871,114,114)
       $g.DrawString($labels[$i],$badgeType,$(if($i -eq 0){$ink}else{$cream}),[Drawing.RectangleF]::new($x,864,128,128),$center)}
  finally {$col.Dispose()}
 }
 $bitmap.Save((Join-Path $dest 'poker3d-holdem-atlas.png'),[Drawing.Imaging.ImageFormat]::Png)
}finally{foreach($o in $badgeType,$center,$mini,$big,$pipfont,$font,$gold,$red,$ink,$cream,$g,$bitmap){$o.Dispose()}}
'Generated the original 52-card and three blind/button texture atlas.'
