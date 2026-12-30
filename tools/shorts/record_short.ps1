# 홍보 쇼츠 촬영 (DOC/design/67, 이슈 #275): -pdshort=N 게임을 4K 창으로 띄워 찍는다. N = 0~9 기본 조커, 10~39 상위 조커, 50 규칙편, 60 트레일러편(-TrailerUpper 로 상위 조커 0~29).
# 기본은 고정 프레임 촬영(-pdshortframes): 게임이 1/60초씩 한 장씩 그리고, 그린 창 화면을 게임이 직접 ffmpeg 으로 넘겨 mp4 를 만들고,
#   효과음도 게임 시각에 맞춰 섞어 같은 이름 .wav 로 쓴다. PC 가 느려도 끊기지 않고, 스피커는 쓰지 않는다 (12/28: 실시간 녹화는 끊김).
#   찍는 동안 게임 창은 실제보다 느리게 돌 수 있다. 창을 최소화하지 말 것 (그려지지 않은 장은 빠진다 → 로그 PDSHORTCAP fail).
# -Realtime: 예전 방식. 창을 ffmpeg gfxcapture 로 실시간 녹화(소리 없음), 게임 소리는 게임이 Saved/Shorts/PDShort_NN.wav 로 녹음.
#   .\record_short.ps1 -N 3
#   .\record_short.ps1 -From 0 -To 39          차례로 여러 편 (이미 있는 mp4 는 건너뜀, -Force 면 다시)
#   .\record_short.ps1 -N 3 -Lang en           영어 화면으로 (-pdlang=1). 결과 이름 끝에 _en
#   .\record_short.ps1 -N 3 -DryRun            실행하지 않고 명령만 보여 줌
# 결과: PDShort_NN.mp4, PDShort_NN.wav, PDShort_NN.log (게임 로그: "PDSHORT <이름> <초>" 표시와 시각)
# 끊김 검사: python tools\shorts\check_smooth.py PDShort_NN.mp4
# 게임이 개발판 저장(SaveGames 의 이어하기 · 진행)과 GameUserSettings.ini 를 덮어쓰므로, 찍기 전에 백업하고 끝나면 되돌린다.
# 화면과 소리를 차지한다. 다른 프로세스는 건드리지 않고, 이 스크립트가 띄운 게임 · ffmpeg 만 다룬다.
[CmdletBinding(DefaultParameterSetName = 'One')]
param(
    [Parameter(Mandatory, ParameterSetName = 'One', Position = 0)][ValidateScript({ ($_ -ge 0 -and $_ -le 39) -or $_ -eq 50 -or $_ -eq 60 })][int]$N,
    [Parameter(Mandatory, ParameterSetName = 'Range')][ValidateRange(0, 39)][int]$From,
    [Parameter(Mandatory, ParameterSetName = 'Range')][ValidateRange(0, 39)][int]$To,
    [ValidateSet('ko', 'en')][string]$Lang = 'ko',
    [string]$OutDir = 'E:\work\ProjectB\Saved\Shorts',
    [string]$Project = 'E:\work\ProjectB\ProjectB.uproject',
    [string]$Editor = 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe',
    [int]$Width = 3840,
    [int]$Height = 2160,
    [int]$WindowTimeout = 180,   # 창이 뜰 때까지 (첫 실행은 셰이더 준비로 오래 걸릴 수 있다)
    [int]$RunTimeout = 0,        # 창이 뜬 뒤 게임이 스스로 꺼질 때까지 (0 = 고정 프레임 900초, 실시간 120초)
    [ValidateRange(0, 29)][int]$TrailerUpper = 28,
    [int]$Seed = -1,             # 조커편 · 규칙편 길 씨앗 (기본 1000+N, 12/30). 길이 안 좋으면 다른 값으로
    [switch]$Realtime,
    [switch]$Force,
    [switch]$DryRun
)
$ErrorActionPreference = 'Stop'
if ($RunTimeout -le 0) { $RunTimeout = if ($Realtime) { 120 } else { 900 } }

$ffmpeg = (Get-Command ffmpeg -ErrorAction Stop).Source
foreach ($p in $Editor, $Project) { if (-not (Test-Path -LiteralPath $p)) { throw "없음: $p" } }

if (-not ('PDShortWin' -as [type])) {
    Add-Type @'
using System; using System.Runtime.InteropServices;
public static class PDShortWin {
    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
    [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
}
'@
}
[void][PDShortWin]::SetProcessDPIAware()

function Start-Tool([string]$Exe, [string]$Arguments, [switch]$Stdin) {
    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = $Exe
    $psi.Arguments = $Arguments
    $psi.UseShellExecute = $false
    $psi.RedirectStandardInput = [bool]$Stdin
    [System.Diagnostics.Process]::Start($psi)
}

# 게임 창이 원하는 크기가 될 때까지 기다린다. 크기가 끝내 안 맞으면 8초 뒤 지금 크기로 찍고 경고.
function Wait-GameWindow($Game) {
    $deadline = (Get-Date).AddSeconds($WindowTimeout)
    $seen = $null
    while ((Get-Date) -lt $deadline) {
        if ($Game.HasExited) { throw "게임이 창을 띄우기 전에 꺼짐 (종료 코드 $($Game.ExitCode))" }
        $Game.Refresh()
        $h = $Game.MainWindowHandle
        if ($h -ne [IntPtr]::Zero) {
            $r = New-Object PDShortWin+RECT
            [void][PDShortWin]::GetClientRect($h, [ref]$r)
            if ($r.R -eq $Width -and $r.B -eq $Height) { return $h }
            if ($r.R -gt 0) {
                if (-not $seen) { $seen = Get-Date }
                elseif (((Get-Date) - $seen).TotalSeconds -gt 8) {
                    Write-Warning "창 크기가 $($r.R)x$($r.B) (원한 크기 ${Width}x${Height}). 이 크기로 녹화"
                    return $h
                }
            }
        }
        Start-Sleep -Milliseconds 100
    }
    throw "$WindowTimeout 초 안에 게임 창이 안 뜸"
}

# 저장 · 설정 파일: 폴더마다 통째로 복사해 두고, 끝나면 내용을 그대로 되돌린다 (찍는 동안 새로 생긴 파일은 백업 폴더로 옮김)
$saved = Join-Path (Split-Path $Project) 'Saved'
function Get-UserFiles {
    @(Get-ChildItem -LiteralPath (Join-Path $saved 'SaveGames') -File -ErrorAction SilentlyContinue) +
    @(Get-Item -LiteralPath (Join-Path $saved 'Config\WindowsEditor\GameUserSettings.ini') -ErrorAction SilentlyContinue)
}
function Backup-UserFiles([string]$Dir) {
    New-Item -ItemType Directory -Force $Dir | Out-Null
    foreach ($f in Get-UserFiles) {
        Copy-Item -LiteralPath $f.FullName $Dir
        if ((Get-FileHash $f.FullName).Hash -ne (Get-FileHash (Join-Path $Dir $f.Name)).Hash) { throw "백업 확인 실패: $($f.FullName)" }
        $f.FullName
    }
}
function Restore-UserFiles([string]$Dir, [string[]]$Files) {
    foreach ($p in $Files) { Copy-Item -LiteralPath (Join-Path $Dir (Split-Path $p -Leaf)) $p -Force }
    foreach ($f in Get-UserFiles) { if ($Files -notcontains $f.FullName) { Move-Item -LiteralPath $f.FullName (Join-Path $Dir "new_$($f.Name)") -Force } }
}

function Invoke-Short([int]$Id) {
    $base = 'PDShort_{0:D2}' -f $Id   # 게임이 쓰는 wav 이름 (언어와 무관)
    $tag = if ($Lang -eq 'ko') { $base } else { "${base}_$Lang" }
    $mp4 = Join-Path $OutDir "$tag.mp4"
    $log = Join-Path $OutDir "$tag.log"
    $gameWav = Join-Path (Split-Path $Project) "Saved\Shorts\$base.wav"
    if ((Test-Path -LiteralPath $mp4) -and -not $Force) { Write-Host "$tag 건너뜀 (이미 있음, 다시 찍으려면 -Force)"; return $true }

    # r.SetRes: 12/1 촬영 때 -ResX 만으로는 1080 창이 떴다 (DOC/design/46 7절)
    $gameArgs = "`"$Project`" -game -pdshort=$Id -pdlang=$(if ($Lang -eq 'en') { 1 } else { 0 }) -pdnosplash -nosplash -windowed -ResX=$Width -ResY=$Height -ForceRes " +
        "-ExecCmds=`"r.SetRes ${Width}x${Height}w`" -abslog=`"$log`""
    if ($Id -eq 60) { $gameArgs += " -pdtrailerupper=$TrailerUpper" }
    if ($Seed -ge 0 -and $Id -ne 60) { $gameArgs += " -pdshortseed=$Seed" }
    if (-not $Realtime) { $gameArgs += " -pdshortframes -pdshortout=`"$mp4`" -pdshortffmpeg=`"$ffmpeg`"" }
    # 창은 핸들로 고른다: 실행 파일 이름(UnrealEditor.exe)으로 고르면 다른 언리얼 창이 잡힐 수 있다
    $ffArgs = '-hide_banner -loglevel warning -nostats -y -filter_complex ' +
        '"gfxcapture=hwnd={0}:capture_cursor=0:max_framerate=60:width=-2:height=-2,hwdownload,format=bgra" ' +
        '-c:v h264_nvenc -preset p4 -rc vbr -cq 18 -b:v 0 -fps_mode cfr -r 60 -movflags +faststart ' +
        "-t $RunTimeout `"$mp4`""
    if ($DryRun) {
        Write-Host "[$tag] `"$Editor`" $gameArgs"
        if ($Realtime) { Write-Host "[$tag] `"$ffmpeg`" $($ffArgs -f '<창 핸들>')" }
        return $true
    }

    New-Item -ItemType Directory -Force $OutDir | Out-Null
    $started = Get-Date
    $game = $null; $rec = $null
    $bak = Join-Path $OutDir "save_backup\$(Get-Date -Format 'yyyyMMdd_HHmmss')_$tag"
    $userFiles = @(Backup-UserFiles $bak)
    # 다른 언어로 찍을 때 먼저 찍은 wav 를 게임이 덮어쓰지 않게 비켜 둔다
    $keepWav = $null
    if (-not $Realtime) { $gameWav = Join-Path $OutDir "$tag.wav" }   # 고정 프레임: 게임이 mp4 옆에 바로 쓴다
    elseif ($tag -ne $base -and (Test-Path -LiteralPath $gameWav)) { $keepWav = "$gameWav.keep"; Move-Item -LiteralPath $gameWav $keepWav -Force }
    try {
        $game = Start-Tool $Editor $gameArgs
        $hwnd = Wait-GameWindow $game
        if ($Realtime) { $rec = Start-Tool $ffmpeg ($ffArgs -f $hwnd.ToInt64()) -Stdin }
        Write-Host "$tag $(if ($Realtime) { '녹화' } else { '고정 프레임 촬영' }) 시작 $(Get-Date -Format 'HH:mm:ss.fff')"
        if (-not $game.WaitForExit($RunTimeout * 1000)) { Write-Warning "$tag 게임이 $RunTimeout 초 안에 안 꺼짐. 이 게임만 끈다" }
    }
    finally {
        # 창이 닫히면 ffmpeg 이 스스로 끝날 수도 있다. 아니면 q 로 멈춰 mp4 를 마무리한다
        if ($rec -and -not $rec.HasExited) {
            try { $rec.StandardInput.Write('q'); $rec.StandardInput.Flush() } catch { }
            if (-not $rec.WaitForExit(30000)) { Write-Warning "$tag ffmpeg 이 안 멈춰 강제로 끔 (mp4 가 깨졌을 수 있음)"; $rec.Kill() }
        }
        if ($game -and -not $game.HasExited) { $game.Kill(); [void]$game.WaitForExit(10000) }
        Restore-UserFiles $bak $userFiles
        if ($Realtime -and $tag -ne $base) {
            if ((Test-Path -LiteralPath $gameWav) -and (Get-Item -LiteralPath $gameWav).LastWriteTime -ge $started) {
                Move-Item -LiteralPath $gameWav (Join-Path (Split-Path $gameWav) "$tag.wav") -Force
            }
            if ($keepWav) { Move-Item -LiteralPath $keepWav $gameWav -Force }
        }
    }
    if ($Realtime) { $gameWav = Join-Path (Split-Path $gameWav) "$tag.wav" }

    $ok = $true
    if ($rec -and $rec.ExitCode -ne 0) { Write-Warning "$tag ffmpeg 종료 코드 $($rec.ExitCode)"; $ok = $false }
    if (-not (Test-Path -LiteralPath $mp4) -or (Get-Item -LiteralPath $mp4).Length -lt 100KB) { Write-Warning "$tag mp4 가 없거나 너무 작음"; $ok = $false }
    if ((Test-Path -LiteralPath $gameWav) -and (Get-Item -LiteralPath $gameWav).LastWriteTime -ge $started) {
        $wav = Join-Path $OutDir "$tag.wav"
        if ([IO.Path]::GetFullPath($wav) -ne [IO.Path]::GetFullPath($gameWav)) { Copy-Item -LiteralPath $gameWav $wav -Force }
    }
    else { Write-Warning "$tag 게임 소리 wav 가 새로 안 생김: $gameWav"; $ok = $false }
    if (Test-Path -LiteralPath $log) {
        Select-String -LiteralPath $log -Pattern 'PDSHORT ' | ForEach-Object { Write-Host "  $($_.Line)" }
        if (Select-String -LiteralPath $log -Pattern 'PDSHORT (craft|lay)-fail' -Quiet) { Write-Warning "$tag 장면 만들기 실패 표시가 로그에 있음"; $ok = $false }
        Select-String -LiteralPath $log -Pattern 'PDSHORTCAP ' | ForEach-Object { Write-Host "  $($_.Line)" }
        if (-not $Realtime -and (-not (Select-String -LiteralPath $log -Pattern 'PDSHORTCAP done' -Quiet) -or (Select-String -LiteralPath $log -Pattern 'PDSHORTCAP fail' -Quiet))) {
            Write-Warning "$tag 고정 프레임 촬영이 제대로 안 끝남 (로그의 PDSHORTCAP 줄)"; $ok = $false
        }
    }
    Write-Host "$tag $(if ($ok) { '완료' } else { '확인 필요' }): $mp4"
    return $ok
}

if ($PSCmdlet.ParameterSetName -eq 'Range') {
    if ($From -gt $To) { throw "-From 이 -To 보다 큼" }
    $ids = $From..$To
}
else { $ids = @($N) }

$bad = @()
foreach ($id in $ids) {
    try { if (-not (Invoke-Short $id)) { $bad += $id } }
    catch { Write-Warning ('PDShort_{0:D2} 실패: {1}' -f $id, $_.Exception.Message); $bad += $id }
}
if ($bad.Count) { Write-Host "다시 볼 것: $($bad -join ', ')"; exit 1 }
exit 0
