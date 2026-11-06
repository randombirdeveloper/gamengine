param(
    [string]$InputPath = "C:\Users\Syrox\.gemini\antigravity\brain\f1e790f0-c076-4932-a979-dc4e50d359db\landing_bg_1793992551073.jpg",
    [string]$OutTexPath = "data\assets\textures\fps_landing_bg.tex",
    [string]$OutPngPath = "data\assets\textures\fps_landing_bg.png"
)

Add-Type -AssemblyName System.Drawing

$src = [System.Drawing.Bitmap]::FromFile($InputPath)
$w = $src.Width
$h = $src.Height

$src.Save($OutPngPath, [System.Drawing.Imaging.ImageFormat]::Png)

$rect = New-Object System.Drawing.Rectangle(0, 0, $w, $h)
$bmpData = $src.LockBits($rect, [System.Drawing.Imaging.ImageLockMode]::ReadOnly, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)

$stride = [Math]::Abs($bmpData.Stride)
$byteCount = $stride * $h
$rawBytes = New-Object byte[] $byteCount
[System.Runtime.InteropServices.Marshal]::Copy($bmpData.Scan0, $rawBytes, 0, $byteCount)
$src.UnlockBits($bmpData)
$src.Dispose()

$rgbaBytes = New-Object byte[] ($w * $h * 4)
$dstIdx = 0
for ($y = 0; $y -lt $h; $y++) {
    $rowStart = $y * $stride
    for ($x = 0; $x -lt $w; $x++) {
        $srcIdx = $rowStart + ($x * 4)
        $b = $rawBytes[$srcIdx]
        $g = $rawBytes[$srcIdx + 1]
        $r = $rawBytes[$srcIdx + 2]
        $a = $rawBytes[$srcIdx + 3]
        $rgbaBytes[$dstIdx] = $r
        $rgbaBytes[$dstIdx + 1] = $g
        $rgbaBytes[$dstIdx + 2] = $b
        $rgbaBytes[$dstIdx + 3] = $a
        $dstIdx += 4
    }
}

$fs = [System.IO.File]::Create($OutTexPath)
$bw = New-Object System.IO.BinaryWriter($fs)
$bw.Write([uint32]0x54584554)
$bw.Write([uint32]$w)
$bw.Write([uint32]$h)
$bw.Write([uint32]4)
$bw.Write($rgbaBytes)
$bw.Flush()
$bw.Close()
$fs.Close()

Write-Output "COOKED_LANDING_ART: $w x $h -> $OutTexPath"
