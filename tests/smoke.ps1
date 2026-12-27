# Giải nén bộ phát hành vào đường dẫn có dấu, mở launcher thật, chụp màn hình rồi đóng.
$ErrorActionPreference = 'Stop'
$out = New-Item -ItemType Directory -Force build/smoke
$dir = Join-Path $env:RUNNER_TEMP 'Trò chơi của tôi'
Expand-Archive dist/GSDD_VietHoa_PC.zip $dir -Force
$app = Join-Path $dir 'Golden Sun Dark Dawn VH'
$p = Start-Process (Join-Path $app 'Golden Sun Dark Dawn VH.exe') -PassThru
$title = ''
for ($i = 0; $i -lt 30 -and -not $title; $i++) { Start-Sleep 1; $p.Refresh(); if ($p.HasExited) { throw "Launcher tự thoát, mã $($p.ExitCode)" }; $title = $p.MainWindowTitle }
Start-Sleep 3
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
$b = [Windows.Forms.Screen]::PrimaryScreen.Bounds
$bmp = New-Object Drawing.Bitmap $b.Width, $b.Height
[Drawing.Graphics]::FromImage($bmp).CopyFromScreen(0, 0, 0, 0, $bmp.Size)
$bmp.Save((Join-Path $out 'launcher.png'))
if ($title -notlike 'Golden Sun: Dark Dawn*') { throw "Không thấy cửa sổ launcher (tiêu đề: '$title')" }
if (-not (Select-String -Quiet 'Trò chơi của tôi' (Join-Path $app 'melonDS/portable/melonDS.toml') -Encoding utf8)) { throw 'Cài đặt không ghi đúng đường dẫn có dấu' }
if (Select-String -Quiet 'EnableCheats = true' (Join-Path $app 'melonDS/portable/melonDS.toml')) { throw 'Cheat đang bật sẵn' }
$null = $p.CloseMainWindow()
if (-not $p.WaitForExit(10000)) { $p.Kill(); throw 'Launcher không chịu đóng' }
"PASS: launcher mở, ghi cài đặt và đóng bình thường (tiêu đề: $title)"
