Add-Type -AssemblyName System.Drawing
$b = New-Object System.Drawing.Bitmap 64,64
$g = [System.Drawing.Graphics]::FromImage($b)
$g.SmoothingMode = 'AntiAlias'
$g.TextRenderingHint = 'AntiAliasGridFit'
$g.Clear([System.Drawing.Color]::FromArgb(0,55,145))
$f = New-Object System.Drawing.Font('Arial',19,[System.Drawing.FontStyle]::Italic)
$sf = New-Object System.Drawing.StringFormat
$sf.Alignment = 'Center'
$sf.LineAlignment = 'Center'
$g.DrawString('PS4',$f,[System.Drawing.Brushes]::White,[System.Drawing.RectangleF]::new(0,0,64,64),$sf)
$ms = New-Object System.IO.MemoryStream
$b.Save($ms,[System.Drawing.Imaging.ImageFormat]::Png)
$png = $ms.ToArray()
$stream = [System.IO.File]::Create((Join-Path (Get-Location) 'build/app.ico'))
$w = New-Object System.IO.BinaryWriter($stream)
$w.Write([uint16]0); $w.Write([uint16]1); $w.Write([uint16]1)
$w.Write([byte]64); $w.Write([byte]64); $w.Write([byte]0); $w.Write([byte]0)
$w.Write([uint16]1); $w.Write([uint16]32); $w.Write([uint32]$png.Length); $w.Write([uint32]22); $w.Write([byte[]]$png)
$w.Dispose(); $g.Dispose(); $b.Dispose(); $f.Dispose(); $sf.Dispose(); $ms.Dispose()
Set-Content -Path build/app.rc -Value '101 ICON "app.ico"' -Encoding ascii
