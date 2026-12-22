#!/usr/bin/env bash
# Scripts/Run.sh
# CStar Project
# Copyright (C) 2026 CStar Developer kljj04

set -Eeuo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

MAKEFILE="Makefiles/Makefile"
JOBS="$(nproc)"
LOG_DIR="Logs"
LOG_FILE="$LOG_DIR/Build.log"
START_TIME=$EPOCHREALTIME

if [[ -t 1 && -z "${NO_COLOR:-}" ]]; then
    RESET=$'\033[0m'
    BOLD=$'\033[1m'
    MAUVE=$'\033[38;2;203;166;247m'
    BLUE=$'\033[38;2;137;180;250m'
    GREEN=$'\033[38;2;166;227;161m'
    RED=$'\033[38;2;243;139;168m'
    YELLOW=$'\033[38;2;249;226;175m'
    GRAY=$'\033[38;2;127;132;156m'
else
    RESET=""
    BOLD=""
    MAUVE=""
    BLUE=""
    GREEN=""
    RED=""
    YELLOW=""
    GRAY=""
fi

Info()
{
    printf '%s[CSTAR]%s %s\n' "$BLUE" "$RESET" "$*"
}

Success()
{
    printf '%s[ OK ]%s %s\n' "$GREEN" "$RESET" "$*"
}

Error()
{
    printf '%s[ERROR]%s %s\n' "$RED" "$RESET" "$*" >&2
}

PrintBanner()
{
    local Width
    local Line

    Width="$(tput cols 2>/dev/null || printf '%s' "${COLUMNS:-80}")"

    if [[ ! "$Width" =~ ^[1-9][0-9]*$ ]]; then
        Width=80
    fi

    printf -v Line '%*s' "$Width" ''
    Line="${Line// /━}"

    printf '%s%sCStar Build System%s\n' "$BOLD" "$MAUVE" "$RESET"
    printf '%s%s%s\n\n' "$BLUE" "$Line" "$RESET"
}

GetElapsedTime()
{
    awk -v Start="$START_TIME" -v End="$EPOCHREALTIME" \
        'BEGIN { printf "%.2f", End - Start }'
}

PrintUsage()
{
    cat <<EOF
Usage: ./Scripts/Run.sh [OPTION] [FRAMEWORK] [MAKE_ARGS...]

  -b, --build       Build Linux
  -w, --windows     Build Windows
  -a, --all         Build Linux and Windows
  -r, --run         Build and run Linux (default)
  -c, --clean       Clean build artifacts
  -R, --rebuild     Clean, build and run Linux
  -f, --format      Format source files
  -h, --help        Show this help

Frameworks:

  --sdl3            Use SDL3 (default)
  --gtk4            Use GTK4
EOF
}

RunMake()
{
    local Target="$1"
    local Status
    local -a PipelineStatus

    mkdir -p "$LOG_DIR"

    if make -f "$MAKEFILE" --no-print-directory --silent \
        -j"$JOBS" -Otarget "$Target" "${MAKE_ARGS[@]}" 2>&1 \
        | tee "$LOG_FILE"; then
        PipelineStatus=("${PIPESTATUS[@]}")
    else
        PipelineStatus=("${PIPESTATUS[@]}")
    fi

    Status="${PipelineStatus[0]}"

    if (( Status == 0 && PipelineStatus[1] != 0 )); then
        Status="${PipelineStatus[1]}"
    fi

    sed -i -E 's/\x1b\[[0-9;]*m//g' "$LOG_FILE"

    return "$Status"
}

Build()
{
    Info "Building CStar ($FRAMEWORK)..."

    RunMake "$1"

    if grep -Eq '^\[(CC|LD|LINK|AR)\]' "$LOG_FILE"; then
        Success "Build completed."
    else
        printf '%s[ OK ]%s Up To Date\n' "$GREEN" "$RESET"
    fi
}

Clean()
{
    Info "Cleaning build artifacts..."
    RunMake Clean
    Success "Clean completed."
}

Format()
{
    Info "Formatting source files..."
    RunMake Format
    Success "Formatting completed."
}

Run()
{
    local Target="Build/Binaries/LINUX/$FRAMEWORK/CStar"

    if [[ ! -x "$Target" ]]; then
        Error "Executable not found: $Target"
        return 1
    fi

    Info "Launching CStar ($FRAMEWORK)..."
    printf '\n'

    "./$Target"
}

PrintExit()
{
    local Status="$1"
    local Elapsed

    Elapsed="$(GetElapsedTime)"

    if (( Status == 0 )); then
        printf '\n%s[ OK ] Process Exited with code 0 (%s seconds)%s\n' "$GREEN" "$Elapsed" "$RESET"
    else
        printf '\n%s[ERROR] Process Exited with code %d (%s seconds)%s\n' "$RED" "$Status" "$Elapsed" "$RESET" >&2
    fi
}

OnExit()
{
    local Status=$?

    trap - EXIT
    PrintExit "$Status"

    exit "$Status"
}

MODE="--run"
FRAMEWORK="SDL3"
MAKE_ARGS=()

while (( $# > 0 )); do
    case "$1" in
        -b|--build|-w|--windows|-a|--all|-r|--run|-c|--clean|-R|--rebuild|-f|--format|-h|--help)
            MODE="$1"
            ;;
        --sdl3)
            FRAMEWORK="SDL3"
            ;;
        --gtk4)
            FRAMEWORK="GTK4"
            ;;
        FRAMEWORK=SDL3)
            FRAMEWORK="SDL3"
            ;;
        FRAMEWORK=GTK4)
            FRAMEWORK="GTK4"
            ;;
        FRAMEWORK=*)
            Error "Unsupported framework: ${1#FRAMEWORK=}"
            exit 1
            ;;
        *)
            MAKE_ARGS+=("$1")
            ;;
    esac

    shift
done

MAKE_ARGS+=("FRAMEWORK=$FRAMEWORK")

case "$MODE" in
    -h|--help)
        PrintUsage
        exit 0
        ;;
esac

PrintBanner

trap OnExit EXIT

case "$MODE" in
    -b|--build)
        Build BuildLinux
        ;;
    -w|--windows)
        Build BuildWindows
        ;;
    -a|--all)
        Build BuildAll
        ;;
    -r|--run)
        Build BuildLinux
        Run
        ;;
    -c|--clean)
        Clean
        ;;
    -R|--rebuild)
        Clean
        Build BuildLinux
        Run
        ;;
    -f|--format)
        Format
        ;;
    *)
        Error "Unknown option: $MODE"
        PrintUsage
        exit 1
        ;;
esac