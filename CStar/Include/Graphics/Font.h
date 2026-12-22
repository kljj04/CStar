// CStar/Include/Graphics/Font.h
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#pragma once

#include <Types.h>
#include <SDL3/SDL.h>

#include <SDL3_ttf/SDL_ttf.h>

SDL_Surface *FontRasterizeFace(CONST CHAR8 *Path, INT32 Face, CONST CHAR8 *Text);
TTF_Font *FontOpenFace(CONST CHAR8 *Path, INT32 Face);
VOID      FontInit(SDL_Renderer *Renderer);
TTF_Text *FontCreateText(CONST CHAR8 *Text);
TTF_Text *FontCreateTextForEngine(TTF_TextEngine *Engine, CONST CHAR8 *Text);
TTF_Text *FontCreateIconText(TTF_TextEngine *Engine, CONST CHAR8 *Text);
TTF_Text *FontCreateSmallIconText(CONST CHAR8 *Text);
TTF_Font *FontSwapPrimary(TTF_Font *Font);
VOID      FontDraw(TTF_Text *Text, FLOAT32 X, FLOAT32 Y);
VOID      FontDestroy(VOID);
