Add-Type -AssemblyName System.Drawing

$ProjectRoot = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$MasterPath  = Join-Path $ProjectRoot 'Art\UI\app_icon_master_1024.png'
$Emblem512   = Join-Path $ProjectRoot 'Art\UI\app_icon_emblem.png'
$ContactPng  = Join-Path $ProjectRoot 'Art\UI\app_icon_contact_sheet.png'
$IcoPath     = Join-Path $ProjectRoot 'Build\Windows\Application.ico'
$SplashDir   = Join-Path $ProjectRoot 'Content\Splash'
$SplashBmp   = Join-Path $SplashDir 'Splash.bmp'
$EdSplashBmp = Join-Path $SplashDir 'EdSplash.bmp'

New-Item -ItemType Directory -Force -Path (Split-Path -Parent $IcoPath) | Out-Null
New-Item -ItemType Directory -Force -Path $SplashDir | Out-Null

function Resize-SquareBitmap {
    param([System.Drawing.Image]$Src, [int]$Size)
    $bmp = New-Object System.Drawing.Bitmap($Size, $Size, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.Clear([System.Drawing.Color]::Transparent)
    $g.CompositingQuality = [System.Drawing.Drawing2D.CompositingQuality]::HighQuality
    $g.InterpolationMode  = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $g.SmoothingMode      = [System.Drawing.Drawing2D.SmoothingMode]::HighQuality
    $g.PixelOffsetMode    = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
    $g.DrawImage($Src, (New-Object System.Drawing.Rectangle(0, 0, $Size, $Size)))
    $g.Dispose()
    return $bmp
}

$srcImg = [System.Drawing.Image]::FromFile($MasterPath)

try {
    # 1. Export 512x512 crisp RGBA emblem for Cooked /Game/UI/Textures/app_icon_emblem
    $bmp512 = Resize-SquareBitmap -Src $srcImg -Size 512
    $bmp512.Save($Emblem512, [System.Drawing.Imaging.ImageFormat]::Png)
    $bmp512.Dispose()

    # 2. Build Multi-Resolution Windows .ico (16, 24, 32, 48, 64, 128, 256 PNG-in-ICO RGBA)
    $sizes = @(16, 24, 32, 48, 64, 128, 256)
    $pngBlobs = @()
    foreach ($sz in $sizes) {
        $resized = Resize-SquareBitmap -Src $srcImg -Size $sz
        $ms = New-Object System.IO.MemoryStream
        $resized.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png)
        $pngBlobs += ,($ms.ToArray())
        $ms.Dispose()
        $resized.Dispose()
    }

    $fs = [System.IO.File]::Open($IcoPath, [System.IO.FileMode]::Create, [System.IO.FileAccess]::Write)
    $bw = New-Object System.IO.BinaryWriter($fs)
    # ICONDIR header: reserved(0), type(1=icon), count
    $bw.Write([uint16]0)
    $bw.Write([uint16]1)
    $bw.Write([uint16]$sizes.Count)

    $offset = 6 + (16 * $sizes.Count)
    for ($i = 0; $i -lt $sizes.Count; $i++) {
        $sz = $sizes[$i]
        $blob = $pngBlobs[$i]
        $dimByte = if ($sz -ge 256) { [byte]0 } else { [byte]$sz }
        $bw.Write($dimByte)            # Width
        $bw.Write($dimByte)            # Height
        $bw.Write([byte]0)             # ColorCount
        $bw.Write([byte]0)             # Reserved
        $bw.Write([uint16]1)           # Planes
        $bw.Write([uint16]32)          # BitCount (32bpp RGBA)
        $bw.Write([uint32]$blob.Length)# BytesInRes
        $bw.Write([uint32]$offset)     # ImageOffset
        $offset += $blob.Length
    }
    foreach ($blob in $pngBlobs) {
        $bw.Write($blob)
    }
    $bw.Flush()
    $bw.Dispose()
    $fs.Dispose()

    # 3. Compose Luxury 720x380 24-bit Splash.bmp & EdSplash.bmp for UE 5.9 Startup
    $sw = 720; $sh = 380
    $splash = New-Object System.Drawing.Bitmap($sw, $sh, [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
    $sg = [System.Drawing.Graphics]::FromImage($splash)
    $sg.CompositingQuality = [System.Drawing.Drawing2D.CompositingQuality]::HighQuality
    $sg.InterpolationMode  = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $sg.SmoothingMode      = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $sg.TextRenderingHint  = [System.Drawing.Text.TextRenderingHint]::ClearTypeGridFit

    # Midnight celestial teal gradient background
    $gradBrush = New-Object System.Drawing.Drawing2D.LinearGradientBrush(
        (New-Object System.Drawing.Point(0, 0)),
        (New-Object System.Drawing.Point($sw, $sh)),
        [System.Drawing.Color]::FromArgb(255, 7, 22, 34),
        [System.Drawing.Color]::FromArgb(255, 16, 52, 66)
    )
    $sg.FillRectangle($gradBrush, 0, 0, $sw, $sh)
    $gradBrush.Dispose()

    # Subtle radial glow behind emblem
    $gp = New-Object System.Drawing.Drawing2D.GraphicsPath
    $gp.AddEllipse(40, 28, 320, 320)
    $pgb = New-Object System.Drawing.Drawing2D.PathGradientBrush($gp)
    $pgb.CenterColor = [System.Drawing.Color]::FromArgb(75, 86, 226, 212)
    $pgb.SurroundColors = @([System.Drawing.Color]::FromArgb(0, 7, 22, 34))
    $sg.FillEllipse($pgb, 40, 28, 320, 320)
    $pgb.Dispose(); $gp.Dispose()

    # Double Art-Deco Gold & Teal Border
    $penGold = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(215, 220, 178, 96), 2.0)
    $penTeal = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(110, 96, 228, 214), 1.0)
    $sg.DrawRectangle($penGold, 12, 12, $sw - 25, $sh - 25)
    $sg.DrawRectangle($penTeal, 18, 18, $sw - 37, $sh - 37)
    $penGold.Dispose(); $penTeal.Dispose()

    # Draw high-res 3D emblem on left
    $sg.DrawImage($srcImg, (New-Object System.Drawing.Rectangle(66, 70, 240, 240)))

    # Right typography
    $fTitle = New-Object System.Drawing.Font('Georgia', 34, [System.Drawing.FontStyle]::Bold)
    $fSub   = New-Object System.Drawing.Font('Microsoft YaHei UI', 14, [System.Drawing.FontStyle]::Bold)
    $fTag   = New-Object System.Drawing.Font('Microsoft YaHei UI', 10, [System.Drawing.FontStyle]::Regular)
    $bGold  = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 245, 220, 155))
    $bCyan  = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 105, 240, 223))
    $bCream = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(245, 242, 238, 226))
    $bMuted = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(200, 169, 198, 208))

    $sg.DrawString('FATE THEATER · TAROT STRATEGY', $fTag, $bCyan, 336, 114)
    $sg.DrawString('FOOLCARDS', $fTitle, $bGold, 332, 138)
    $sg.DrawString('愚者牌 · N EDITION', $fSub, $bCream, 336, 200)
    $penDiv = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(140, 220, 178, 96), 1.2)
    $sg.DrawLine($penDiv, 336, 236, 650, 236)
    $penDiv.Dispose()
    $sg.DrawString('4 回合三场地策略卡牌 · 单一共享 54 张牌库', $fTag, $bMuted, 336, 248)
    $sg.DrawString('v1.0.0-rc1  ·  Unreal Engine 5.9', $fTag, $bMuted, 336, 274)

    $fTitle.Dispose(); $fSub.Dispose(); $fTag.Dispose()
    $bGold.Dispose(); $bCyan.Dispose(); $bCream.Dispose(); $bMuted.Dispose()
    $sg.Dispose()

    $splash.Save($SplashBmp, [System.Drawing.Imaging.ImageFormat]::Bmp)
    $splash.Save($EdSplashBmp, [System.Drawing.Imaging.ImageFormat]::Bmp)
    $splash.Dispose()

    # 4. Generate Multi-Size Dark/Light Contact Sheet for Visual Legibility Audit
    $cw = 920; $ch = 560
    $sheet = New-Object System.Drawing.Bitmap($cw, $ch, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $cg = [System.Drawing.Graphics]::FromImage($sheet)
    $cg.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $cg.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $cg.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::ClearTypeGridFit

    # Top half: Dark Windows 11 Taskbar/Desktop; Bottom half: Light Windows Theme
    $bDark = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 16, 24, 32))
    $bLight = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 236, 241, 246))
    $cg.FillRectangle($bDark, 0, 0, $cw, 280)
    $cg.FillRectangle($bLight, 0, 280, $cw, 280)
    $bDark.Dispose(); $bLight.Dispose()

    $fLbl = New-Object System.Drawing.Font('Segoe UI', 10, [System.Drawing.FontStyle]::Bold)
    $bLblLight = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(220, 225, 235, 240))
    $bLblDark  = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(220, 30, 42, 54))

    $previewSizes = @(256, 128, 64, 48, 32, 24, 16)
    $x = 28
    foreach ($sz in $previewSizes) {
        $resized = Resize-SquareBitmap -Src $srcImg -Size $sz
        $yDark = 240 - $sz
        $yLight = 520 - $sz
        $cg.DrawImage($resized, $x, $yDark, $sz, $sz)
        $cg.DrawImage($resized, $x, $yLight, $sz, $sz)
        $cg.DrawString("${sz}px", $fLbl, $bLblLight, $x, 248)
        $cg.DrawString("${sz}px", $fLbl, $bLblDark, $x, 528)
        $resized.Dispose()
        $x += ($sz + 32)
    }
    $fLbl.Dispose(); $bLblLight.Dispose(); $bLblDark.Dispose()
    $cg.Dispose()
    $sheet.Save($ContactPng, [System.Drawing.Imaging.ImageFormat]::Png)
    $sheet.Dispose()

    Write-Output "Generated ICO: $IcoPath ($((Get-Item $IcoPath).Length) bytes)"
    Write-Output "Generated Emblem512: $Emblem512 ($((Get-Item $Emblem512).Length) bytes)"
    Write-Output "Generated Splash: $SplashBmp ($((Get-Item $SplashBmp).Length) bytes)"
    Write-Output "Generated ContactSheet: $ContactPng ($((Get-Item $ContactPng).Length) bytes)"
}
finally {
    $srcImg.Dispose()
}
