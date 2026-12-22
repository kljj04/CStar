#!/usr/bin/env pwsh
# Scripts/Run.ps1
# CStar Project
# Copyright (C) 2026 CStar Developer kljj04

$ErrorActionPreference = "Stop"
$PSNativeCommandUseErrorActionPreference = $false

$RootDir = Split-Path -Parent $PSScriptRoot
Set-Location $RootDir

$Makefile = "Makefiles/Makefile"
$Jobs = [Environment]::ProcessorCount
$LogDir = "Logs"
$LogFile = "$LogDir/Build.log"
$Timer = [System.Diagnostics.Stopwatch]::StartNew()

$NativeTarget = if ($IsWindows) { "BuildWindows" } else { "BuildLinux" }

if (![Console]::IsOutputRedirected -and !$env:NO_COLOR)
{
    $Esc = [char]27
    $Reset = "$Esc[0m"
    $Bold = "$Esc[1m"
    $Mauve = "$Esc[38;2;203;166;247m"
    $Blue = "$Esc[38;2;137;180;250m"
    $Green = "$Esc[38;2;166;227;161m"
    $Red = "$Esc[38;2;243;139;168m"
    $Yellow = "$Esc[38;2;249;226;175m"
    $Gray = "$Esc[38;2;127;132;156m"
}
else
{
    $Reset = ""
    $Bold = ""
    $Mauve = ""
    $Blue = ""
    $Green = ""
    $Red = ""
    $Yellow = ""
    $Gray = ""
}

function Info
{
    param([string]$Message)

    Write-Host "${Blue}[CSTAR]${Reset} $Message"
}

function Success
{
    param([string]$Message)

    Write-Host "${Green}[ OK ]${Reset} $Message"
}

function PrintError
{
    param([string]$Message)

    [Console]::Error.WriteLine("${Red}[ERROR]${Reset} $Message")
}

function PrintBanner
{
    $Width = 80

    try
    {
        if (![Console]::IsOutputRedirected)
        {
            $Width = [Console]::WindowWidth
        }
    }
    catch
    {
        $Width = 80
    }

    if ($Width -lt 1)
    {
        $Width = 80
    }

    $Line = "━" * $Width

    Write-Host "${Bold}${Mauve}CStar Build System${Reset}"
    Write-Host "${Blue}${Line}${Reset}"
    Write-Host ""
}

function PrintUsage
{
    Write-Host @"
Usage: ./Scripts/Run.ps1 [OPTION] [FRAMEWORK] [MAKE_ARGS...]

  -b, --build       Build native platform
  -l, --linux       Build Linux
  -w, --windows     Build Windows
  -a, --all         Build Linux and Windows
  -r, --run         Build and run (default)
  -c, --clean       Clean build artifacts
  -R, --rebuild     Clean, build and run
  -f, --format      Format source files
  -h, --help        Show this help

Frameworks:

  --sdl3            Use SDL3 (default)
  --gtk4            Use GTK4
"@
}

function RunMake
{
    param([string]$Target)

    New-Item -ItemType Directory -Force -Path $LogDir | Out-Null

    $Encoding = [System.Text.UTF8Encoding]::new($false)
    $Writer = [System.IO.StreamWriter]::new(
        [System.IO.Path]::GetFullPath($LogFile),
        $false,
        $Encoding
    )

    $Status = 0

    try
    {
        & make -f $Makefile --no-print-directory --silent `
            "-j$Jobs" -Otarget $Target @MakeArgs 2>&1 |
            ForEach-Object {
                $Line = $_.ToString()
                $Plain = $Line -replace '\x1b\[[0-9;]*m', ''

                Write-Host $Line
                $Writer.WriteLine($Plain)
            }

        $Status = $LASTEXITCODE
    }
    finally
    {
        $Writer.Dispose()
    }

    if ($Status -ne 0)
    {
        $script:ExitCode = $Status
        throw "Make failed with exit code $Status."
    }
}

function Build
{
    param([string]$Target)

    Info "Building CStar ($Framework)..."

    RunMake $Target

    if (Select-String -Path $LogFile -Pattern '^\[(CC|LD|LINK|AR)\]' -Quiet)
    {
        Success "Build completed."
    }
    else
    {
        Success "Up To Date"
    }
}

function Clean
{
    Info "Cleaning build artifacts..."
    RunMake "Clean"
    Success "Clean completed."
}

function Format
{
    Info "Formatting source files..."
    RunMake "Format"
    Success "Formatting completed."
}

function Run
{
    $Executable = if ($IsWindows)
    {
        "Build/Binaries/WINDOWS/$Framework/CStar.exe"
    }
    else
    {
        "Build/Binaries/LINUX/$Framework/CStar"
    }

    if (!(Test-Path -LiteralPath $Executable -PathType Leaf))
    {
        throw "Executable not found: $Executable"
    }

    Info "Launching CStar ($Framework)..."
    Write-Host ""

    & (Join-Path $RootDir $Executable)

    if ($LASTEXITCODE -ne 0)
    {
        $script:ExitCode = $LASTEXITCODE
        throw "CStar exited with code $LASTEXITCODE."
    }
}

function PrintExit
{
    param([int]$Status)

    $Timer.Stop()
    $Elapsed = $Timer.Elapsed.TotalSeconds.ToString(
        "F2",
        [System.Globalization.CultureInfo]::InvariantCulture
    )

    Write-Host ""

    if ($Status -eq 0)
    {
        Write-Host "${Green}[ OK ] Process Exited with code 0 ($Elapsed seconds)${Reset}"
    }
    else
    {
        PrintError "Process Exited with code $Status ($Elapsed seconds)"
    }
}

$Mode = "--run"
$Framework = "SDL3"
$MakeArgs = @()
$ExitCode = 0

foreach ($Argument in $args)
{
    switch -CaseSensitive ($Argument)
    {
        { $_ -cin @("-b", "--build", "-l", "--linux", "-w", "--windows", "-a", "--all", "-r", "--run", "-c", "--clean", "-R", "--rebuild", "-f", "--format", "-h", "--help") }
        {
            $Mode = $Argument
            break
        }

        { $_ -cin @("--sdl3", "FRAMEWORK=SDL3") }
        {
            $Framework = "SDL3"
            break
        }

        { $_ -cin @("--gtk4", "FRAMEWORK=GTK4") }
        {
            $Framework = "GTK4"
            break
        }

        { $_ -clike "FRAMEWORK=*" }
        {
            PrintError "Unsupported framework: $($Argument.Substring(10))"
            exit 1
        }

        default
        {
            $MakeArgs += $Argument
        }
    }
}

$MakeArgs += "FRAMEWORK=$Framework"

if ($Mode -cin @("-h", "--help"))
{
    PrintUsage
    exit 0
}

PrintBanner

try
{
    switch -CaseSensitive ($Mode)
    {
        { $_ -cin @("-b", "--build") }
        {
            Build $NativeTarget
            break
        }

        { $_ -cin @("-l", "--linux") }
        {
            Build "BuildLinux"
            break
        }

        { $_ -cin @("-w", "--windows") }
        {
            Build "BuildWindows"
            break
        }

        { $_ -cin @("-a", "--all") }
        {
            Build "BuildAll"
            break
        }

        { $_ -cin @("-r", "--run") }
        {
            Build $NativeTarget
            Run
            break
        }

        { $_ -cin @("-c", "--clean") }
        {
            Clean
            break
        }

        { $_ -cin @("-R", "--rebuild") }
        {
            Clean
            Build $NativeTarget
            Run
            break
        }

        { $_ -cin @("-f", "--format") }
        {
            Format
            break
        }

        default
        {
            PrintUsage
            throw "Unknown option: $Mode"
        }
    }
}
catch
{
    if ($ExitCode -eq 0)
    {
        $ExitCode = 1
    }

    PrintError $_.Exception.Message
}
finally
{
    PrintExit $ExitCode
}

exit $ExitCode