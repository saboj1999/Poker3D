param([Parameter(Mandatory=$true)][string]$GlyphSource,[Parameter(Mandatory=$true)][string]$Output)
$ErrorActionPreference='Stop'
$source = (Resolve-Path -LiteralPath $GlyphSource).Path
Add-Type -AssemblyName System.Drawing
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.Drawing.Drawing2D;
public static class CashierArt {
    static Color C(string hex) { return ColorTranslator.FromHtml("#"+hex); }
    static void Round(Graphics g, RectangleF r, float d, string fill, string stroke) {
        using(var p=new GraphicsPath()) {
            p.AddArc(r.X,r.Y,d,d,180,90);p.AddArc(r.Right-d,r.Y,d,d,270,90);
            p.AddArc(r.Right-d,r.Bottom-d,d,d,0,90);p.AddArc(r.X,r.Bottom-d,d,d,90,90);p.CloseFigure();
            using(var brush=new SolidBrush(C(fill)))g.FillPath(brush,p);
            if(stroke!=null)using(var pen=new Pen(C(stroke),.8f))g.DrawPath(pen,p);
        }
    }
    public static void Write(string input,string output) {
        using(var dest=new Bitmap(512,2304,PixelFormat.Format32bppArgb))
        using(var glyph=new Bitmap(input)) {
            if(glyph.Width!=512||glyph.Height!=960)throw new ArgumentException("unexpected supplied glyph atlas size");
            using(var g=Graphics.FromImage(dest)){
                g.SmoothingMode=SmoothingMode.AntiAlias;
                string[] fills={"221e1a","292420","302a25","302a25","d9b47d","40372e","b99462","342d26","4b4134","d9b47d","534c43","d9b47d","000000"};
                string[] borders={"66553c",null,null,"574838",null,"936f43",null,"433929",null,null,null,null,null};
                for(int i=0;i<fills.Length;++i){
                    int x=2+36*i;
                    if(i<8)Round(g,new RectangleF(x+.8f,2.8f,30.4f,30.4f),i==0?21:16,fills[i],borders[i]);
                    else if(i==11)using(var b=new SolidBrush(C(fills[i])))g.FillEllipse(b,x+1,3,30,30);
                    else using(var b=new SolidBrush(i==12?Color.FromArgb(98,0,0,0):C(fills[i])))g.FillRectangle(b,x,2,32,32);
                }
            }
            string[] inks={"f8f0e2","bfb4a5","e2bd80","abd0af","211b16","fff4e4","e8c489","b1d8b6","211b16"};
            for(int tone=0;tone<inks.Length;++tone) {
                var color=C(inks[tone]);
                for(int y=0;y<240;++y)for(int x=0;x<512;++x) {
                    int alpha=glyph.GetPixel(x,y).A;
                    if(tone>=5 && x%32>=3)alpha=Math.Max(alpha,glyph.GetPixel(x-1,y).A*3/4);
                    if(alpha!=0)dest.SetPixel(x,64+240*tone+y,Color.FromArgb(alpha,color));
                }
            }
            dest.Save(output,ImageFormat.Png);
        }
    }
}
'@
[CashierArt]::Write($source,[IO.Path]::GetFullPath($Output))
