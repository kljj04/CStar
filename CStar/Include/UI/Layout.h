// CStar/Include/UI/Layout.h
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#pragma once

#include <Types.h>
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

VOID    LayoutInit(SDL_Renderer *Renderer);
VOID    LayoutResize(FLOAT32 Width, FLOAT32 Height);
BOOLEAN LayoutHandleEvent(CONST SDL_Event *Event);
VOID    LayoutRender(SDL_Renderer *Renderer);
VOID    LayoutSetFont(TTF_Font *Font);
VOID    LayoutDestroy(VOID);