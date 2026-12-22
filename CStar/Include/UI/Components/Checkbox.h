// CStar/Include/UI/Components/Checkbox.h
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#pragma once

#include <Types.h>
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

BOOLEAN CheckboxToggleAt(CONST SDL_FRect *Bounds, CONST SDL_FPoint *Point, BOOLEAN *Checked);
VOID    CheckboxDraw(SDL_Renderer *Renderer, CONST SDL_FRect *Bounds, BOOLEAN Checked, TTF_Text *Mark);
