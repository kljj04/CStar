// CStar/Include/UI/SubWindow.h
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#pragma once

#include <Graphics/Font.h>

typedef struct
{
    SDL_Window     *Window;
    SDL_Renderer   *Renderer;
    TTF_TextEngine *TextEngine;
} SUB_WINDOW;

BOOLEAN SubWindowCreate(SUB_WINDOW *SubWindow, CONST CHAR8 *Title, INT32 Width, INT32 Height, INT32 MinWidth, INT32 MinHeight);
VOID    SubWindowDestroy(SUB_WINDOW *SubWindow);
