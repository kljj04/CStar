# 설정과 아이콘 매핑
[English](../en/Settings.md) · 한국어

오른쪽 위 메뉴의 **Settings…** 또는 **Ctrl+Alt+S**로 설정 창을 엽니다. **Appearance**에서 UI 글꼴과 탐색기 아이콘 크기를 바꿀 수 있습니다. 선택은 즉시 미리 적용되며 **확인**은 저장하고 닫기, **적용**은 저장하고 유지, **취소**는 마지막 저장값으로 되돌리기입니다.

## 사용자 설정 파일

| 환경 | 경로 |
| --- | --- |
| Linux | `$XDG_CONFIG_HOME/CStar/Settings.json` |
| Linux에서 XDG 설정 경로가 없을 때 | `~/.config/CStar/Settings.json` |
| Windows | `%APPDATA%\CStar\Settings.json` |

최소 설정 예시입니다.

```json
{
    "Width": 1280,
    "Height": 800,
    "VSync": true,
    "IconSize": 20
}
```

- `Width`, `Height`는 시작할 때 사용하는 창 크기입니다.
- `VSync`는 메인 창의 수직 동기화 요청입니다.
- `IconSize`는 탐색기 파일·폴더 아이콘의 크기입니다. **12~26px** 범위에서 조정할 수 있습니다.
- `FontPath`, `FontFace`는 선택한 글꼴 파일과 컬렉션 안에서의 번호입니다. 설정 창에서 저장됩니다.

기본 UI 글꼴은 JetBrains PretendardMono NF Compact이고, 없는 글리프는 Pretendard에서 찾습니다. 탐색기의 펼침 화살표와 체크박스 표시는 UI 글꼴을 바꿔도 고정 Nerd Font를 사용합니다.

## 탐색기 아이콘

[CStar/Assets/Icons/Icons.json](../../CStar/Assets/Icons/Icons.json)에 연결 규칙이 있습니다. SVG 경로는 `CStar/Assets/Icons/` 기준입니다.

- `Files`는 파일명 규칙입니다. `Makefile`, `CMakeLists.txt`처럼 전체 이름이 일치하면 확장자보다 먼저 적용합니다.
- `Extensions`는 확장자 규칙입니다. 여러 점이 있는 이름은 `test.ts`처럼 긴 접미사부터 확인합니다.
- `Folders`는 폴더명 규칙입니다. `Closed`와 `Open`에 같은 SVG를 지정하면 펼쳐도 아이콘 모양은 그대로입니다.
- `Defaults`는 매칭되는 규칙이 없을 때 사용합니다.

매핑은 앱 시작 시 읽으므로 JSON을 수정한 뒤 CStar를 다시 열면 됩니다. Atom Material Icons 규칙을 가져온 부분에는 [원본 라이선스](../../CStar/Assets/Icons/Associations-LICENSE.txt)를 함께 둡니다.
