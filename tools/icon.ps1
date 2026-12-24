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
 $p.LineJoin = 'Miter'
 $g.DrawLines($p,[System.Drawing.PointF[]]@([System.Drawing.PointF]::new(28,150),[System.Drawing.PointF]::new(28,101),[System.Drawing.PointF]::new(81,101),[System.Drawing.PointF]::new(81,122),[System.Drawing.PointF]::new(39,122)))
 $g.DrawLines($p,[System.Drawing.PointF[]]@([System.Drawing.PointF]::new(148,101),[System.Drawing.PointF]::new(109,101),[System.Drawing.PointF]::new(109,150),[System.Drawing.PointF]::new(91,150)))
 $g.DrawLines($p,[System.Drawing.PointF[]]@([System.Drawing.PointF]::new(207,101),[System.Drawing.PointF]::new(160,134),[System.Drawing.PointF]::new(228,134)))
 $g.DrawLine($p,207,101,207,150)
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
