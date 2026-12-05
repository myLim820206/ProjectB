# D-538. 영상 · 임시 촬영물은 Git 에 올리지 않는다

- 날짜: 2026-12-05
- 상태: 확정

## 결정
- 영상(mp4 · mov · mkv · webm · avi), 트레일러 음악(flac), 임시 촬영 · 리뷰용 스크린샷은 저장소에 올리지 않는다. `.gitignore` 로 막는다 (`*.mp4` 등, `_store*/`, `_trailer/`, `_shots*/`, `shots/`).
- 파일 전달용 `tmp/` 브랜치를 만들지 않는다. 다른 PC 나 스레드에 넘길 파일은 프로젝트 파일(`/mnt/project-files/`)이나 클라우드 드라이브로 넘긴다.
- 12/1 에 만든 `tmp/` 브랜치 9개(store-capture 1~3, store-final 1~3, trailer-assets, early-shots, recipe-shots)는 지운다. 최종 트레일러 5개 언어와 음악 · 스크립트는 프로젝트 파일 `steam-trailer/` 에 백업했다.

## 이유
- 12/5 측정: GitHub 저장소 약 804 MiB 중 약 670 MiB 가 `tmp/` 브랜치의 영상이었다. 새로 클론하면 모든 브랜치가 같이 받아진다.
- main 히스토리만은 약 135 MiB (지금 트리 43 MiB). 브랜치만 지우면 강제 푸시 없이 대부분이 줄어든다.

## 대안
- main 히스토리 재작성(git filter-repo)으로 지운 옛 그림 91 MiB 까지 뺀다: 강제 푸시와 세 PC 재클론이 필요하고, GitHub 의 옛 PR 기록(refs/pull)이 옛 데이터를 붙잡고 있어 GitHub 쪽 용량은 거의 안 줄어서 하지 않는다.
- 문서 그림을 LFS 로 옮긴다: 지금 크기로는 이득이 작아 하지 않는다.
