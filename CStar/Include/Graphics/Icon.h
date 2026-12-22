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
VOID IconDestroy(VOID);
