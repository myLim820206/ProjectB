# 홍보 쇼츠 여러 편 이어 찍기 (이슈 #275): 촬영 → 편집 → 끊김 검사를 편마다 하고, 한 편이 실패해도 다음 편으로 넘어간다.
#   .\tools\shorts\batch_shorts.ps1 -List 0,1,2 -Lang ko
#   .\tools\shorts\batch_shorts.ps1 -From 0 -To 39 -Lang en -Skip 3,15,20
# 결과: <OutDir>\out\short_NN_<lang>.mp4, 표 <OutDir>\out\batch_<lang>_<시각>.csv (편, 촬영, 편집, 끊김 줄, 길이, 메모)
# 디스크: 남은 공간이 -MinFreeGB 보다 적으면 멈춘다. 원본(PDShort_NN*.mp4)은 편집이 끝나면 -KeepRaw 가 없을 때 지운다.
# 화면을 쓰니 임씨가 PC 를 써야 하면 Ctrl+C 로 멈춘다 (지금 편만 버려지고, 끝난 편은 남는다).
param(
    [int[]]$List = @(),
    [int]$From = -1,
    [int]$To = -1,
    [int[]]$Skip = @(),
    [ValidateSet('ko', 'en')][string]$Lang = 'ko',
    [string]$Root = 'E:\work\ProjectB',
    [string]$OutDir = 'E:\work\ProjectB\Saved\Shorts',
    [string]$Font = 'E:\work\ProjectB\Saved\Shorts\fonts\BagelFatOne-Regular.ttf',
    [string]$Music = 'E:\work\ProjectB\DOC\assets\audio\music_ingame.wav',
    [string]$Logo = 'E:\work\ProjectB\DOC\assets\steam-store\library_logo.png',
    [int]$MinFreeGB = 30,
    [switch]$KeepRaw
)
$ErrorActionPreference = 'Continue'
if ($List.Count -eq 0) {
    if ($From -lt 0 -or $To -lt $From) { throw '-List 또는 -From/-To 가 필요' }
    $List = $From..$To
}
$List = $List | Where-Object { $Skip -notcontains $_ }
foreach ($p in $Font, $Music, $Logo) { if (-not (Test-Path -LiteralPath $p)) { throw "없음: $p" } }
$tools = Join-Path $Root 'tools\shorts'
$out = Join-Path $OutDir 'out'
New-Item -ItemType Directory -Force -Path $out | Out-Null
$stamp = Get-Date -Format 'MMdd_HHmm'
$csv = Join-Path $out "batch_${Lang}_$stamp.csv"
'n,record,edit,smooth_runs,seconds,note' | Set-Content -Encoding utf8 $csv

function FreeGB { [math]::Round((Get-PSDrive -Name ($OutDir.Substring(0, 1))).Free / 1GB, 1) }

foreach ($n in $List) {
    $free = FreeGB
    if ($free -lt $MinFreeGB) { "$n,skip,skip,,,disk ${free}GB" | Add-Content $csv; Write-Warning "디스크 ${free}GB: 멈춤"; break }
    $tag = '{0:D2}' -f $n
    $suf = if ($Lang -eq 'en') { '_en' } else { '' }
    $raw = Join-Path $OutDir "PDShort_$tag$suf"
    $rec = 'ok'; $edit = 'ok'; $runs = ''; $sec = ''; $note = ''
    Write-Host "=== $tag $Lang (남은 디스크 ${free}GB) ==="
    try { & (Join-Path $tools 'record_short.ps1') -N $n -Lang $Lang -Force -ErrorAction Stop } catch { $rec = 'fail'; $note = ($_.Exception.Message -replace '[,\r\n]', ' ') }
    if ($rec -eq 'ok' -and -not (Test-Path "$raw.mp4")) { $rec = 'fail'; $note = 'mp4 없음' }
    if ($rec -eq 'ok') {
        $log = "$raw.log"
        if (Test-Path $log) {
            $w = Select-String -Path $log -Pattern 'PDSHORT.*(fail|no-clear|timeout)' | Select-Object -First 3 | ForEach-Object { $_.Line.Trim() }
            if ($w) { $note = ($w -join ' / ') -replace ',', ' ' }
        }
        $dst = Join-Path $out "short_${tag}_$Lang.mp4"
        & python (Join-Path $tools 'make_short.py') --joker $n --lang $Lang --video "$raw.mp4" --wav "$raw.wav" --marks $log --music $Music --font $Font --logo $Logo --out $dst --nvenc
        if ($LASTEXITCODE -ne 0 -or -not (Test-Path $dst)) { $edit = 'fail' }
        else {
            $sec = & ffprobe -v error -show_entries format=duration -of csv=p=0 $dst
            $sm = & python (Join-Path $tools 'check_smooth.py') $dst 2>&1 | Out-String
            $m = [regex]::Match(($sm -split "`n")[0], '(\d+)\s*$')  # 첫 줄 끝 숫자 = 이어진 곳 수
            $runs = if ($m.Success) { $m.Groups[1].Value } else { '?' }
            if (-not $KeepRaw) { Remove-Item -ErrorAction SilentlyContinue "$raw.mp4" }
        }
    } else { $edit = 'skip' }
    "$n,$rec,$edit,$runs,$sec,$note" | Add-Content $csv
}
Write-Host "표: $csv"
