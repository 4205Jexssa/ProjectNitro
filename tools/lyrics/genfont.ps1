# Genera src/lyrics/font.inc: atlas alpha (8 bits) de los glifos que usa la cancion.
# Uso: powershell -ExecutionPolicy Bypass -File tools/lyrics/genfont.ps1
param(
    [string]$FontFile = "C:\Windows\Fonts\Bodoni Bk BT Book Italic.ttf",
    [int]$Px = 56,
    [string]$Out = "$PSScriptRoot\..\..\src\lyrics\font.inc"
)
Add-Type -AssemblyName System.Drawing

# Solo los caracteres que aparecen en la letra + titulo
$chars = " abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789,.-'!?:" + [string][char]0xED + [char]0xFA + [char]0xF3 + [char]0xE1 + [char]0xE9 + [char]0xF1 + [char]0xBF + [char]0xA1 + [char]0x2014

$pfc = New-Object System.Drawing.Text.PrivateFontCollection
$pfc.AddFontFile($FontFile)
$fam = $pfc.Families[0]
$style = [System.Drawing.FontStyle]::Regular
if (-not $fam.IsStyleAvailable($style)) { $style = [System.Drawing.FontStyle]::Italic }
$font = New-Object System.Drawing.Font($fam, [single]$Px, $style, [System.Drawing.GraphicsUnit]::Pixel)
$ascent = [math]::Round($Px * $fam.GetCellAscent($style) / $fam.GetEmHeight($style))

$fmt = [System.Drawing.StringFormat]::GenericTypographic.Clone()
$fmt.FormatFlags = $fmt.FormatFlags -bor [System.Drawing.StringFormatFlags]::MeasureTrailingSpaces

$cell = $Px * 2
$pad = [int]($Px / 2)
$glyphs = @()
$atlas = New-Object System.Collections.Generic.List[byte]

foreach ($ch in $chars.ToCharArray()) {
    $bmp = New-Object System.Drawing.Bitmap($cell, $cell, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.Clear([System.Drawing.Color]::Black)
    $g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAlias
    $g.DrawString([string]$ch, $font, [System.Drawing.Brushes]::White, [single]$pad, [single]$pad, $fmt)
    $adv = [math]::Round($g.MeasureString([string]$ch, $font, 1000, $fmt).Width)
    $g.Dispose()

    $rect = New-Object System.Drawing.Rectangle(0, 0, $cell, $cell)
    $data = $bmp.LockBits($rect, [System.Drawing.Imaging.ImageLockMode]::ReadOnly, $bmp.PixelFormat)
    $raw = New-Object byte[] ($data.Stride * $cell)
    [System.Runtime.InteropServices.Marshal]::Copy($data.Scan0, $raw, 0, $raw.Length)
    $bmp.UnlockBits($data); $bmp.Dispose()

    # caja minima con tinta
    $x0 = $cell; $y0 = $cell; $x1 = -1; $y1 = -1
    for ($y = 0; $y -lt $cell; $y++) { for ($x = 0; $x -lt $cell; $x++) {
        if ($raw[$y * $data.Stride + $x * 4 + 2] -gt 0) {
            if ($x -lt $x0) { $x0 = $x }; if ($x -gt $x1) { $x1 = $x }
            if ($y -lt $y0) { $y0 = $y }; if ($y -gt $y1) { $y1 = $y } } } }
    $off = $atlas.Count
    if ($x1 -lt 0) { $w = 0; $h = 0; $ox = 0; $oy = 0 }
    else {
        $w = $x1 - $x0 + 1; $h = $y1 - $y0 + 1; $ox = $x0 - $pad; $oy = $y0 - ($pad + $ascent)
        for ($y = $y0; $y -le $y1; $y++) { for ($x = $x0; $x -le $x1; $x++) { $atlas.Add($raw[$y * $data.Stride + $x * 4 + 2]) } }
    }
    $glyphs += "    {{0x{0:X4}, {1}, {2}, {3}, {4}, {5}, {6}}}," -f [int]$ch, $ox, $oy, $w, $h, $adv, $off
}

$sb = New-Object System.Text.StringBuilder
[void]$sb.AppendLine("// GENERADO por tools/lyrics/genfont.ps1 - no editar a mano")
[void]$sb.AppendLine("// Fuente: $([IO.Path]::GetFileName($FontFile)) @ ${Px}px. Formato: {codepoint, ox, oy (desde baseline), w, h, avance, offset en FONT_ATLAS}")
[void]$sb.AppendLine("static const int FONT_PX = $Px;")
[void]$sb.AppendLine("static const int FONT_ASCENT = $ascent;")
[void]$sb.AppendLine("static const GlyphDef FONT_GLYPHS[] = {")
foreach ($l in $glyphs) { [void]$sb.AppendLine($l) }
[void]$sb.AppendLine("};")
[void]$sb.AppendLine("static const uint8_t FONT_ATLAS[] = {")
$arr = $atlas.ToArray()
for ($i = 0; $i -lt $arr.Length; $i += 32) {
    $end = [math]::Min($i + 32, $arr.Length) - 1
    [void]$sb.AppendLine("    " + (($arr[$i..$end] | ForEach-Object { $_ }) -join ",") + ",")
}
[void]$sb.AppendLine("};")
[IO.File]::WriteAllText((Resolve-Path (Split-Path $Out)).Path + "\" + (Split-Path $Out -Leaf), $sb.ToString())
Write-Host "glifos: $($glyphs.Count)  atlas: $($arr.Length) bytes  ascent: $ascent"
