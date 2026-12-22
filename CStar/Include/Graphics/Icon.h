// CStar/Include/Graphics/Icon.h
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#pragma once

#include <Types.h>
#include <SDL3/SDL.h>

VOID IconInit(SDL_Renderer *Renderer);
VOID IconDrawFolder(SDL_Renderer *Renderer, FLOAT32 X, FLOAT32 Y);
VOID IconDrawMore(SDL_Renderer *Renderer, FLOAT32 X, FLOAT32 Y);
VOID IconDrawSettings(SDL_Renderer *Renderer, FLOAT32 X, FLOAT32 Y);
VOID IconDrawExplorerEntry(SDL_Renderer *Renderer, CONST CHAR8 *Name, BOOLEAN Directory, BOOLEAN Expanded, FLOAT32 X, FLOAT32 Y, INT32 Size);
VOID IconDestroy(VOID);
