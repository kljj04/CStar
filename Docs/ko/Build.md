# 빌드와 실행
[English](../en/Build.md) · 한국어

## Linux x86-64

필요한 도구는 Bash, GNU Make, Clang(C23), LLD, pkg-config, CPM입니다. SDL3로 창과 입력을 처리하고, OpenGL 렌더러를 사용합니다.

Ubuntu 저장소에서 해당 패키지를 제공하는 버전이라면 다음 이름으로 개발 패키지를 설치할 수 있습니다.

```bash
sudo apt install make clang lld pkg-config libsdl3-dev libsdl3-ttf-dev libsdl3-image-dev libfontconfig-dev
```

Makefile이 사용하는 pkg-config 이름은 `sdl3`, `sdl3-ttf`, `sdl3-image`, `fontconfig`입니다.

저장소 루트에서 `cpm install`을 실행하면 `CPM.cfg`에 선언된 cJSON을 설치하고 빌드에 필요한 `Makefiles/CPMCONF.mk`를 준비합니다. 이후 실행은 Bash 래퍼를 사용합니다.

| 명령 | 동작 |
| --- | --- |
| `./Scripts/Run.sh -r` | 빌드 후 실행 |
| `./Scripts/Run.sh -b` | Linux 빌드 |
| `./Scripts/Run.sh -c` | 빌드 결과 삭제 |
| `./Scripts/Run.sh -R` | 빌드 결과 삭제 후 다시 빌드하고 실행 |
| `./Scripts/Run.sh -f` | clang-format-21로 소스 정리 |

실행 파일은 `Build/Binaries/LINUX/SDL3/CStar`에 생성됩니다. 빌드 로그는 `Logs/Build.log`에 기록됩니다. 앱이 저장소 루트 기준으로 글꼴과 아이콘을 읽으므로, 실행 파일을 직접 열 때도 작업 디렉터리는 저장소 루트로 맞춥니다.

### Wayland에서 창 밖 드래그가 끊길 때

환경에 따라 스플리터를 잡고 창 밖으로 나가면 Wayland 마우스 캡처가 끊길 수 있습니다. XWayland가 있는 환경에서는 이번 실행에만 X11을 선택할 수 있습니다.

```bash
SDL_VIDEO_DRIVER=x11 ./Scripts/Run.sh -r
```

## Windows 대상

`./Scripts/Run.sh -w`는 Linux 호스트에서 Windows x86-64로 교차 빌드하는 대상입니다. `Makefiles/Windows.mk`는 MinGW 대상 Clang과 `/opt/cstar-windows/lib/pkgconfig` 아래의 Windows용 SDL3 패키지를 전제로 합니다. Windows에서 실제 실행은 아직 확인하지 않았습니다.
