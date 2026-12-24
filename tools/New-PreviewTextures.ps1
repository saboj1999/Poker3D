$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$path = Join-Path $PSScriptRoot '../assets/textures'
New-Item -ItemType Directory -Force -Path $path | Out-Null
foreach ($name in 'floor','cube') {
    $bmp = [System.Drawing.Bitmap]::new(128,128)
    try {
        for ($y=0; $y -lt 128; $y++) {
            for ($x=0; $x -lt 128; $x++) {
                $noise = (($x*17 + $y*31 + $x*$y*3) % 9)-4
                if ($name -eq 'floor') {
                    $r=83; $g=57; $b=39
                    if (((($x -shr 4)+($y -shr 4)) % 2) -eq 0) {$r=104; $g=77; $b=53}
                    if (($x % 16 -eq 0) -or ($y % 16 -eq 0)) {$r=55; $g=38; $b=28}
                } else {
                    $r=25; $g=132; $b=111
                    if (($x -lt 8) -or ($y -lt 8) -or ($x -ge 120) -or ($y -ge 120)) {$r=205; $g=169; $b=91}
                }
                $bmp.SetPixel($x,$y,[System.Drawing.Color]::FromArgb(($r+$noise),($g+$noise),($b+$noise)))
            }
        }
        $bmp.Save((Join-Path $path "poker3d-$name.png"),[System.Drawing.Imaging.ImageFormat]::Png)
    } finally {$bmp.Dispose()}
}
