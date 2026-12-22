// CStar/Include/Config/Settings.h
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#pragma once

#include <Types.h>

#define CSTAR_ICON_SIZE_MIN     12
#define CSTAR_ICON_SIZE_DEFAULT 20
#define CSTAR_ICON_SIZE_MAX     26

#define CSTAR_FONT_PRETENDARD_MONO 0
#define CSTAR_FONT_JETBRAINS_MONO  1

typedef struct
{
    INT32   Width;
    INT32   Height;
    BOOLEAN VSync;
    INT32   Font;
    INT32   FontFace;
    INT32   IconSize;
    CHAR8   FontPath[4096];
} CSTAR_SETTINGS;

CSTAR_SETTINGS SettingsLoad(VOID);
BOOLEAN        SettingsSaveAppearance(CONST CHAR8 *FontPath, INT32 FontFace, INT32 IconSize);
