# 소스 구조
[English](../en/Architecture.md) · 한국어

```text
CStar/
├── CStar.c          SDL 초기화와 메인 이벤트 루프
├── Assets/          글꼴, SVG, 아이콘 매핑
├── Include/         모듈 헤더
└── Source/
    ├── Config/      사용자 설정 읽기와 저장
    ├── Graphics/    글꼴, 시스템 글꼴 목록, SVG 텍스처
    └── UI/
        ├── Components/  Button, Checkbox, Dropdown, TextInput, Scrollbar
        ├── Explorer.c   폴더 트리와 읽기 전용 텍스트 보기
        ├── Layout.c     메인 창 영역 배치와 메뉴
        ├── Modal.c      메인 창 안에서 열리는 확인 팝업
        ├── SettingsWindow.c  설정 화면과 변경값 적용
        ├── Splitter.c   사이드바 너비 조절
        └── SubWindow.c  독립 SDL 창과 렌더러의 생성·정리
Common/              공용 C 타입
Makefiles/           플랫폼별 빌드 규칙
Scripts/             빌드와 실행 진입점
```

메인 루프는 화면에 변화가 없으면 SDL 이벤트를 기다립니다. 입력과 창 이벤트가 모이면 처리한 뒤 화면을 다시 그립니다. 팝업 애니메이션 동안에만 짧은 간격으로 프레임을 갱신합니다.

탐색기는 폴더를 펼칠 때 하위 항목을 읽고, 화면에 들어오는 행을 그립니다. SVG 텍스처는 처음 필요할 때 지정 크기로 래스터화해 재사용합니다. 설정 창의 글꼴 목록은 보이는 최대 다섯 행만 각 글꼴로 래스터화하며, 표시 범위가 바뀌면 이전 텍스처를 해제합니다.
