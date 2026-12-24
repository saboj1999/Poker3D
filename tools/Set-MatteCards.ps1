$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$r=Join-Path $PSScriptRoot '..\assets\textures'
$files=@(Get-Item -LiteralPath "$r\poker3d-holdem-atlas.png","$r\poker3d-card-back.png")+
       @(Get-ChildItem -LiteralPath $r -Filter 'poker3d-card-ace-*.png')
foreach($f in $files) {
  $original=[Drawing.Bitmap]::new($f.FullName)
  $img=[Drawing.Bitmap]::new($original.Width,$original.Height,[Drawing.Imaging.PixelFormat]::Format32bppArgb)
  $gfx=[Drawing.Graphics]::FromImage($img)
  try {
    $gfx.CompositingMode=[Drawing.Drawing2D.CompositingMode]::SourceCopy
    $gfx.DrawImageUnscaled($original,0,0)
  } finally { $gfx.Dispose(); $original.Dispose() }
  $atlas=$f.Name -eq 'poker3d-holdem-atlas.png'
  $rows=if($atlas){848}else{$img.Height}
  $rect=[Drawing.Rectangle]::new(0,0,$img.Width,$rows)
  $pixels=$img.LockBits($rect,[Drawing.Imaging.ImageLockMode]::ReadWrite,[Drawing.Imaging.PixelFormat]::Format32bppArgb)
  try {
     $row=[byte[]]::new($img.Width*4)
     for($y=0;$y -lt $rows;$y++){
       $address=[IntPtr]::Add($pixels.Scan0,$pixels.Stride*$y)
       [Runtime.InteropServices.Marshal]::Copy($address,$row,0,$row.Length)
       for($i=3;$i -lt $row.Length;$i+=4){$row[$i]=22}
       [Runtime.InteropServices.Marshal]::Copy($row,0,$address,$row.Length)
     }
  } finally { $img.UnlockBits($pixels) }
  try {
    if($img.GetPixel(32,32).A -ne 22){throw "Card alpha was not updated"}
    if($atlas -and $img.GetPixel(64,920).A -eq 22){throw "Marker region affected"}
    $img.Save($f.FullName,[Drawing.Imaging.ImageFormat]::Png)
  } finally {$img.Dispose()}
  $f.Name
}
