# 큰 글자(-pdbigtext) 5개 언어 잘림 확인 촬영 (#267, QA 2차 촬영 스크립트에서 bt_ 장면만). 개발 에디터 바이너리 -game 으로 장면마다 한 번씩 켜고, 새로 생긴 스크린샷과 PDLayout.log 를 Saved\LangQA 로 옮긴다.
# 아무것도 지우지 않는다. 우리가 띄운 프로세스만 시간 넘으면 끈다.
param([string]$UE = "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe", [int[]]$Langs = @(0,1,2,3,4))
$ErrorActionPreference = 'Stop'
$Proj  = 'E:\work\ProjectB'
$Shots = "$Proj\Saved\Screenshots\WindowsEditor"
$Out   = "$Proj\Saved\BigTextQA"
$Log   = "$Out\run.log"
New-Item -ItemType Directory -Force $Out | Out-Null
if (-not (Test-Path $UE)) { throw "UnrealEditor.exe 없음: $UE" }

function Run([int]$L, [int]$W, [int]$H, [string]$Tag, [string[]]$Extra) {
  $Dir = "$Out\L${L}_$H"
  New-Item -ItemType Directory -Force $Dir | Out-Null
  $T0 = Get-Date
  $A = @("$Proj\ProjectB.uproject", '-game', '-pdstress', '-pdnosplash', '-pdlayoutquiet', '-windowed', "-ResX=$W", "-ResY=$H", '-ForceRes', "-pdlang=$L") + $Extra
  $P = Start-Process -FilePath $UE -ArgumentList $A -PassThru
  $Ok = $P.WaitForExit(150000)
  if (-not $Ok) { $P.Kill(); Add-Content $Log "TIMEOUT L$L $H $Tag" }
  Start-Sleep -Seconds 2
  $N = 0
  if (Test-Path $Shots) {
    Get-ChildItem $Shots -Recurse -Filter *.png | Where-Object { $_.LastWriteTime -gt $T0 } | ForEach-Object { Move-Item $_.FullName "$Dir\${Tag}__$($_.Name)" -Force; $N++ }
  }
  $LL = "$Proj\Saved\Logs\PDLayout.log"
  $Hits = 0
  if ((Test-Path $LL) -and ((Get-Item $LL).LastWriteTime -gt $T0)) { Copy-Item $LL "$Dir\${Tag}__PDLayout.log" -Force; $Hits = (Get-Content $LL).Count }
  Add-Content $Log ("{0:HH:mm:ss} L{1} {2} {3} shots={4} layout_lines={5} exit_ok={6}" -f (Get-Date), $L, $H, $Tag, $N, $Hits, $Ok)
}

$Big = [ordered]@{
  bt_base     = @('-pdqa=btbase', '-pdbigtext')
  bt_settings = @('-pdqa=btsettings', '-pdsettings', '-pdbigtext')
  bt_rec0     = @('-pdqa=btrec0', '-pdrecipe=0', '-pdbigtext')
  bt_rec1     = @('-pdqa=btrec1', '-pdrecipe=1', '-pdbigtext')
  bt_reward   = @('-pdqa=btreward', '-pdbigtext')
  bt_overtoast= @('-pdqa=btover+toast', '-pdbigtext')
  bt_pause    = @('-pdqa=btpause', '-pdpause', '-pdbigtext')
  bt_mh8      = @('-pdqa=btmh8', '-pdmenuhover=8', '-pdbigtext')
  bt_codex1   = @('-pdqa=btcodex1', '-pdbigtext')
  bt_unlock2  = @('-pdqa=btunlock2', '-pdbigtext')
  bt_tipj     = @('-pdqa=bttipj', '-pdbigtext')
  bt_tipt     = @('-pdqa=bttipt', '-pdbigtext')
}
$Small = @('bt_base', 'bt_tipt') # 1280x800 (스팀덱 16:10, D4): 위아래 띠가 바탕색인지

Add-Content $Log "=== start $(Get-Date)  git $(git -C $Proj rev-parse --short HEAD)"
foreach ($L in $Langs) {
  foreach ($K in $Big.Keys) { Run $L 1920 1080 $K $Big[$K] }
  foreach ($K in $Small)    { Run $L 1280 800  $K $Big[$K] }
}
Add-Content $Log "=== done $(Get-Date)"
$Zip = "$Proj\Saved\BigTextQA.zip"
Compress-Archive -Path "$Out\*" -DestinationPath $Zip -Force
Add-Content $Log "zip $Zip $((Get-Item $Zip).Length) bytes"
