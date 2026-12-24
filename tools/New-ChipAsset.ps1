[CmdletBinding()]
param([string] $OutputDir = (Join-Path $PSScriptRoot '..\assets\textures'))

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$dst = [IO.Path]::GetFullPath($OutputDir)
New-Item -ItemType Directory -Force -Path $dst | Out-Null
function Color([string] $hex) { [Drawing.ColorTranslator]::FromHtml($hex) }
function Disc([Drawing.Graphics] $g, [float] $radius, [string] $hex) {
    $brush = [Drawing.SolidBrush]::new((Color $hex))
    try { $g.FillEllipse($brush,256-$radius,256-$radius,2*$radius,2*$radius) }
    finally { $brush.Dispose() }
}
function Ring([Drawing.Graphics] $g, [float] $radius, [float] $width, [string] $hex) {
    $pen = [Drawing.Pen]::new((Color $hex),$width)
    try { $g.DrawEllipse($pen,256-$radius,256-$radius,2*$radius,2*$radius) }
    finally { $pen.Dispose() }
}
function Label([Drawing.Graphics] $g, [string] $value, [string] $family, [float] $size, [float] $y, [string] $hex) {
    $f = [Drawing.Font]::new($family,$size,[Drawing.FontStyle]::Bold,[Drawing.GraphicsUnit]::Pixel)
    $brush = [Drawing.SolidBrush]::new((Color $hex))
    $format = [Drawing.StringFormat]::new()
    try {
        $format.Alignment = [Drawing.StringAlignment]::Center
        $format.LineAlignment = [Drawing.StringAlignment]::Center
        $g.DrawString($value,$f,$brush,[Drawing.PointF]::new(256,$y),$format)
    } finally { $format.Dispose(); $brush.Dispose(); $f.Dispose() }
}
function Make-Chip([string] $name, [string] $value, [string] $polymer, [string] $contrast, [string] $pinstripe, [string] $shadow) {
    $face = [Drawing.Bitmap]::new(512,512,[Drawing.Imaging.PixelFormat]::Format24bppRgb)
    $g = [Drawing.Graphics]::FromImage($face)
    $spot = [Drawing.SolidBrush]::new((Color $contrast))
    $trim = [Drawing.SolidBrush]::new((Color $pinstripe))
    try {
        $g.SmoothingMode = [Drawing.Drawing2D.SmoothingMode]::AntiAlias
        $g.TextRenderingHint = [Drawing.Text.TextRenderingHint]::AntiAliasGridFit
        # A full-bleed face keeps the circular mesh's edge free of transparent seams.
        $g.Clear((Color $polymer))
        for($i=0;$i -lt 8;$i++) {
            $g.ResetTransform()
            $g.TranslateTransform(256,256)
            $g.RotateTransform([float](45*$i))
            $spots = @(-39,22)
            foreach($x in $spots) { $g.FillRectangle($spot,[float]$x,-263,17,78) }
            $g.FillRectangle($trim,-7,-258,14,55)
        }
        $g.ResetTransform()
        Ring $g 245 2 $shadow
        Ring $g 191 5 $shadow
        Ring $g 182 3 $pinstripe
        Disc $g 169 $shadow
        Disc $g 161 '#292324'
        Ring $g 152 2 '#C9A96C'
        Ring $g 146 1 '#79664C'
        Label $g 'POKER 3D' 'Arial' 25 157 '#E7C994'
        Label $g $value 'Georgia' 100 250 '#F7EBD7'
        Label $g 'TABLE CLUB' 'Arial' 22 343 '#E7C994'
        foreach($x in 139,373) {
            $g.FillEllipse($trim,$x-6,250,12,12)
        }
        $face.Save((Join-Path $dst "poker3d-chip-$name-face.png"),[Drawing.Imaging.ImageFormat]::Png)
    } finally { $trim.Dispose(); $spot.Dispose(); $g.Dispose(); $face.Dispose() }

    # Eight periodic inlays. Strip wraps cleanly at U=0/1.
    $side = [Drawing.Bitmap]::new(512,32,[Drawing.Imaging.PixelFormat]::Format24bppRgb)
    $g = [Drawing.Graphics]::FromImage($side)
    $edge = [Drawing.SolidBrush]::new((Color $shadow))
    $spot = [Drawing.SolidBrush]::new((Color $contrast))
    $trim = [Drawing.SolidBrush]::new((Color $pinstripe))
    try {
        $g.Clear((Color $polymer))
        for($i=0;$i -le 8;$i++) {
            $x=64*$i
            $g.FillRectangle($spot,$x-16,0,7,32); $g.FillRectangle($spot,$x+9,0,7,32)
            $g.FillRectangle($trim,$x-3,0,6,32)
        }
        $g.FillRectangle($edge,0,0,512,2)
        $g.FillRectangle($edge,0,30,512,2)
        $side.Save((Join-Path $dst "poker3d-chip-$name-side.png"),[Drawing.Imaging.ImageFormat]::Png)
    } finally { $trim.Dispose(); $spot.Dispose(); $edge.Dispose(); $g.Dispose(); $side.Dispose() }
}
Make-Chip 'red' '$5' '#AD303B' '#F1DDC1' '#DBA765' '#74202A'
Make-Chip 'ivory' '$1' '#DECEAC' '#344650' '#9E6140' '#8E7D62'
Make-Chip 'blue' '$10' '#2F65A1' '#F2DFB5' '#87C5DB' '#1D416F'
Make-Chip 'emerald' '$25' '#138365' '#F5E3B5' '#80C5A1' '#0F5546'
Make-Chip 'violet' '$50' '#7446A1' '#F3D8AF' '#C3A0DD' '#512E73'
Make-Chip 'charcoal' '$100' '#353842' '#EDE3D4' '#D0B36E' '#151920'
