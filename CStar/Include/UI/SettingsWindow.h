// CStar/Include/UI/SettingsWindow.h
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#pragma once

#include <Types.h>
#include <SDL3/SDL.h>

VOID    SettingsWindowOpen(VOID);
BOOLEAN SettingsWindowHandleEvent(CONST SDL_Event *Event);
VOID    SettingsWindowRender(VOID);
VOID    SettingsWindowDestroy(VOID);
