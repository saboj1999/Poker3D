$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$dest = Join-Path $PSScriptRoot '../assets/textures'
foreach ($layer in 'wall','panel','ceiling') {
    $img = [System.Drawing.Bitmap]::new(128,128)
    try {
        for ($y=0; $y -lt 128; $y++) {
            for ($x=0; $x -lt 128; $x++) {
                $n=(($x*17+$y*31+$x*$y*3)%11)-5
                switch ($layer) {
                    'wall' {
                        $stripe=if (($x -shr 4) % 2) { 7 } else { 0 }
                        $u=$x%32; $v=$y%32
                        $leaf=if (([Math]::Abs($u-16)*2+[Math]::Abs($v-16)) -lt 12) {8} else {0}
                        $r=43+$stripe+$leaf; $g=65+$stripe+$leaf; $b=55+$stripe+$leaf
                    }
                    'panel' {
                        $xEdge=[Math]::Min($x,127-$x); $yEdge=[Math]::Min($y,127-$y)
                        $grain=[int](5*[Math]::Sin($x*.39+[Math]::Sin($y*.07)))
                        $line=if ($yEdge -lt 4) {29} elseif ($xEdge -lt 3) {-19} elseif ($xEdge -in 7,8,9 -or $yEdge -in 8,9,10) {14} else {0}
                        $r=78+$grain+$line; $g=53+$grain+$line; $b=36+$grain+$line
                    }
                    'ceiling' {
                        $join=if ($x -lt 2 -or $y -lt 2) {-14} elseif ($x -lt 4 -or $y -lt 4) {-5} else {0}
                        $r=181+$join; $g=170+$join; $b=149+$join
                    }
                }
                $img.SetPixel($x,$y,[System.Drawing.Color]::FromArgb(($r+$n),($g+$n),($b+$n)))
            }
        }
        $img.Save((Join-Path $dest "poker3d-room-$layer.png"),[System.Drawing.Imaging.ImageFormat]::Png)
    } finally { $img.Dispose() }
}
