Add-Type -AssemblyName System.Drawing
$sizes = @(16,32,48,64,128,256)
$images = @()
foreach($size in $sizes){
 $b = [System.Drawing.Bitmap]::new($size,$size)
 $g = [System.Drawing.Graphics]::FromImage($b)
 $g.SmoothingMode = 'AntiAlias'
 $g.ScaleTransform($size/256.0,$size/256.0)
 $rect = [System.Drawing.Rectangle]::new(0,0,256,256)
 $bg = [System.Drawing.Drawing2D.LinearGradientBrush]::new($rect,[System.Drawing.Color]::FromArgb(0,92,185),[System.Drawing.Color]::FromArgb(1,15,55),90.0)
 $g.FillRectangle($bg,$rect)
 $p = [System.Drawing.Pen]::new([System.Drawing.Color]::White,8)
 $p.LineJoin = 'Round'
 $g.DrawLines($p,[System.Drawing.PointF[]]@([System.Drawing.PointF]::new(32,152),[System.Drawing.PointF]::new(32,104),[System.Drawing.PointF]::new(83,104),[System.Drawing.PointF]::new(83,126),[System.Drawing.PointF]::new(43,126)))
 $g.DrawLines($p,[System.Drawing.PointF[]]@([System.Drawing.PointF]::new(151,104),[System.Drawing.PointF]::new(113,104),[System.Drawing.PointF]::new(113,152),[System.Drawing.PointF]::new(94,152)))
 $g.DrawLines($p,[System.Drawing.PointF[]]@([System.Drawing.PointF]::new(208,104),[System.Drawing.PointF]::new(162,137),[System.Drawing.PointF]::new(229,137)))
 $g.DrawLine($p,208,104,208,152)
 $ms = [System.IO.MemoryStream]::new()
 $b.Save($ms,[System.Drawing.Imaging.ImageFormat]::Png)
 $images += ,($ms.ToArray())
 $ms.Dispose();$p.Dispose();$bg.Dispose();$g.Dispose();$b.Dispose()
}
$stream = [System.IO.File]::Create((Join-Path (Get-Location) 'build/app.ico'))
$w = [System.IO.BinaryWriter]::new($stream)
$w.Write([uint16]0);$w.Write([uint16]1);$w.Write([uint16]$sizes.Count)
$offset = 6+16*$sizes.Count
for($i=0;$i -lt $sizes.Count;$i++){
 $s = $sizes[$i] % 256
 $w.Write([byte]$s);$w.Write([byte]$s);$w.Write([byte]0);$w.Write([byte]0)
 $w.Write([uint16]1);$w.Write([uint16]32);$w.Write([uint32]$images[$i].Length);$w.Write([uint32]$offset)
 $offset += $images[$i].Length
}
foreach($png in $images){$w.Write([byte[]]$png)}
$w.Dispose()
Set-Content -Path build/app.rc -Value '101 ICON "app.ico"' -Encoding ascii
