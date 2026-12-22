# CStar
[English](README.md) · 한국어

CStar는 C로 작성한 C 개발용 IDE입니다. SDL3와 OpenGL로 UI를 그리며, 현재는 프로젝트 폴더를 열고 소스 파일을 탐색하는 초기 단계입니다.

## 현재 기능

- 프로젝트 폴더 열기와 펼칠 수 있는 파일 트리
- 텍스트 파일 읽기 전용 미리보기와 세로 스크롤
- 파일명, 확장자, 폴더명에 따른 탐색기 아이콘
- 별도 설정 창에서 시스템 글꼴과 탐색기 아이콘 크기 변경
- 설정의 글꼴 미리보기 입력칸에서 한글 IME 조합 표시

파일 편집과 저장은 아직 구현하지 않았습니다. 미리보기는 최대 2 MiB의 텍스트 파일을 지원합니다.

## Linux에서 실행

Bash, GNU Make, C23을 지원하는 Clang, LLD, pkg-config, CPM이 필요합니다. SDL3, SDL3_ttf, SDL3_image, Fontconfig 개발 패키지도 설치해야 합니다.

저장소 루트에서 실행합니다.

```bash
cpm install
./Scripts/Run.sh -r
```

**Open Folder…** 또는 **Ctrl+O**로 폴더를 열고, 탐색기에서 파일을 선택하면 오른쪽에 내용이 표시됩니다. **Ctrl+Alt+S** 또는 오른쪽 위 메뉴의 **Settings…**에서 설정을 열 수 있습니다.

## 문서

- [빌드와 실행](Docs/ko/Build.md)
- [설정과 아이콘 매핑](Docs/ko/Settings.md)
- [소스 구조](Docs/ko/Architecture.md)
