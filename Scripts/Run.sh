
#!/usr/bin/env bash
# Scripts/Run.sh
# Astar Project
# Copyright (C) 2026 Astar Developer kljj04

set -Eeuo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
BASE_DIR="$(cd -- "${SCRIPT_DIR}/.." && pwd)"

MAKEFILE="Makefiles/Makefile"
TARGET="Build/Astar"
JOBS="$(nproc)"

cd "${BASE_DIR}"

if [[ -t 1 && -z "${NO_COLOR:-}" ]]; then
    RESET=$'\033[0m'
    BOLD=$'\033[1m'
    BLUE=$'\033[38;5;111m'
    GREEN=$'\033[38;5;114m'
    YELLOW=$'\033[38;5;221m'
    RED=$'\033[38;5;203m'
    GRAY=$'\033[38;5;245m'
else
    RESET=""
    BOLD=""
    BLUE=""
    GREEN=""
    YELLOW=""
    RED=""
    GRAY=""
fi

Info()
{
    printf '%s[ASTAR]%s %s\n' "${BLUE}" "${RESET}" "$*"
}

Success()
{
    printf '%s[ OK ]%s  %s\n' "${GREEN}" "${RESET}" "$*"
}

Error()
{
    printf $'\n%s[ERROR]%s %s\n' "${RED}" "${RESET}" "$*" >&2
}

Header()
{
    printf '\n%s%sAstar Build System%s\n' "${BOLD}" "${BLUE}" "${RESET}"
    printf '%s━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━%s\n\n' "${GRAY}" "${RESET}"
}

ShowUsage()
{
    cat <<EOF
Usage: ./Scripts/Run.sh [OPTION]

  -b, --build       Build only
  -r, --run         Build and run (default)
  -c, --clean       Clean build artifacts
  -R, --rebuild     Clean, build and run
  -f, --format      Format source files
  -h, --help        Show this help
EOF
}

Build()
{
    Info "Building Astar..."
    make -f "${MAKEFILE}" -j"${JOBS}"
    Success "Build completed."
}

Clean()
{
    Info "Cleaning build artifacts..."
    make -f "${MAKEFILE}" Clean
    Success "Clean completed."
}

Run()
{
    Info "Launching Astar..."
    printf '\n'
    QT_QPA_PLATFORM=xcb "./${TARGET}"
}

Format()
{
    Info "Formatting source files..."
    make -f "${MAKEFILE}" Format
    Success "Formatting completed."
}

OnError()
{
    local Status=$?
    Error "Operation failed (exit ${Status})."
    exit "${Status}"
}

trap OnError ERR

Mode="${1:---run}"

if [[ "${Mode}" == "-h" || "${Mode}" == "--help" ]]; then
    ShowUsage
    exit 0
fi

Header

case "${Mode}" in
    -b|--build)
        Build
        ;;
    -r|--run)
        Build
        Run
        ;;
    -c|--clean)
        Clean
        ;;
    -R|--rebuild)
        Clean
        Build
        Run
        ;;
    -f|--format)
        Format
        ;;
    *)
        Error "Unknown option: ${Mode}"
        ShowUsage
        exit 1
        ;;
esac
