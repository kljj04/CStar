# Build and run

English · [한국어](../ko/Build.md)

## Linux x86-64

You need Bash, GNU Make, Clang with C23 support, LLD, pkg-config, and CPM. CStar uses SDL3 for windows and input and requests its OpenGL renderer.

On Ubuntu releases that provide these packages:

```bash
sudo apt install make clang lld pkg-config libsdl3-dev libsdl3-ttf-dev libsdl3-image-dev libfontconfig-dev
```

The Makefile looks up `sdl3`, `sdl3-ttf`, `sdl3-image`, and `fontconfig` through pkg-config.

Run `cpm install` from the repository root to restore cJSON from `CPM.cfg` and generate `Makefiles/CPMCONF.mk`. Then use the Bash runner:

| Command | Action |
| --- | --- |
| `./Scripts/Run.sh -r` | Build and run on Linux |
| `./Scripts/Run.sh -b` | Build for Linux |
| `./Scripts/Run.sh -c` | Clean build outputs |
| `./Scripts/Run.sh -R` | Clean, rebuild, and run |
| `./Scripts/Run.sh -f` | Format source files using clang-format-21 |

The executable is written to `Build/Binaries/LINUX/SDL3/CStar`. The build log is `Logs/Build.log`. If you run the executable directly, use the repository root as the working directory so CStar can find its fonts and icons.

### Wayland splitter dragging

On some Wayland setups, dragging the sidebar divider outside the window can lose mouse capture. If XWayland is available, you can use the X11 backend for a single run:

```bash
SDL_VIDEO_DRIVER=x11 ./Scripts/Run.sh -r
```

## Windows target

`./Scripts/Run.sh -w` cross-compiles for Windows x86-64 from Linux. `Makefiles/Windows.mk` expects Clang configured for the MinGW target and Windows SDL3 pkg-config metadata under `/opt/cstar-windows/lib/pkgconfig`. Running the result on Windows has not been verified yet.
