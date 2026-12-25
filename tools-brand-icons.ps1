Add-Type -AssemblyName System.Drawing
$root = Join-Path $PSScriptRoot "assets/icons"
function New-BrandIcon([string]$name, [string]$top, [string]$bottom, [bool]$online) {
    $bmp = [System.Drawing.Bitmap]::new(512,512)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $path = [System.Drawing.Drawing2D.GraphicsPath]::new()
    $path.AddArc(34,34,112,112,180,90); $path.AddArc(366,34,112,112,270,90)
    $path.AddArc(366,366,112,112,0,90); $path.AddArc(34,366,112,112,90,90); $path.CloseFigure()
    $brush = [System.Drawing.Drawing2D.LinearGradientBrush]::new([System.Drawing.Rectangle]::new(34,34,444,444),[System.Drawing.ColorTranslator]::FromHtml($top),[System.Drawing.ColorTranslator]::FromHtml($bottom),45)
    $g.FillPath($brush,$path)
    $rim = [System.Drawing.Pen]::new([System.Drawing.Color]::FromArgb(115,255,255,255),4)
    $g.DrawPath($rim,$path)
    $ink = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb(245,250,255))
    $pen = [System.Drawing.Pen]::new([System.Drawing.Color]::FromArgb(245,250,255),15)
    $pen.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
    $pen.EndCap = [System.Drawing.Drawing2D.LineCap]::Round
    if ($online) {
        $g.DrawEllipse($pen,119,119,274,274)
        $g.DrawEllipse($pen,192,119,128,274)
        $g.DrawLine($pen,125,256,387,256)
        $g.DrawArc($pen,130,168,252,92,15,150)
        $g.DrawArc($pen,130,250,252,92,195,150)
    } else {
        $g.DrawArc($pen,184,104,144,148,180,180)
        $bag = [System.Drawing.Drawing2D.GraphicsPath]::new()
        $pts = [System.Drawing.Point[]]@([System.Drawing.Point]::new(142,208),[System.Drawing.Point]::new(370,208),[System.Drawing.Point]::new(389,375),[System.Drawing.Point]::new(123,375))
        $bag.AddPolygon($pts); $g.FillPath($ink,$bag)
        $dark = [System.Drawing.Pen]::new([System.Drawing.ColorTranslator]::FromHtml($bottom),13)
        $dark.StartCap = [System.Drawing.Drawing2D.LineCap]::Round; $dark.EndCap = [System.Drawing.Drawing2D.LineCap]::Round
        $g.DrawLine($dark,192,299,239,255); $g.DrawLine($dark,239,255,273,288); $g.DrawLine($dark,273,288,322,245)
        $dark.Dispose(); $bag.Dispose()
    }
    $bmp.Save((Join-Path $root $name),[System.Drawing.Imaging.ImageFormat]::Png)
    $pen.Dispose(); $ink.Dispose(); $rim.Dispose(); $brush.Dispose(); $path.Dispose(); $g.Dispose(); $bmp.Dispose()
}
New-BrandIcon "madora_shop.png" "#57C6C2" "#167C83" $false
New-BrandIcon "madora_online.png" "#7D9FFF" "#5146A8" $true
