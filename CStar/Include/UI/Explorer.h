// CStar/Include/UI/Explorer.h
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#pragma once

#include <Graphics/Font.h>

VOID    ExplorerInit(VOID);
BOOLEAN ExplorerHandleDialog(CONST SDL_Event *Event);
BOOLEAN ExplorerHandleEvent(SDL_Window *Window, CONST SDL_Event *Event, CONST SDL_FRect *Sidebar, CONST SDL_FRect *Editor);
VOID    ExplorerRender(SDL_Renderer *Renderer, CONST SDL_FRect *Sidebar, CONST SDL_FRect *Editor);
VOID    ExplorerSetIconSize(INT32 Size);
VOID    ExplorerSetFont(TTF_Font *Font);
VOID    ExplorerDestroy(VOID);
