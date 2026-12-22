// CStar/Include/UI/Components/Button.h
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#pragma once

#include <Graphics/Font.h>

VOID ButtonDrawLabel(TTF_Text *Text, FLOAT32 X, CONST SDL_FRect *Rect);
VOID ButtonFillRounded(SDL_Renderer *Renderer, CONST SDL_FRect *Rect, FLOAT32 Radius);
BOOLEAN ButtonIsHovered(SDL_Renderer *Renderer, CONST SDL_FRect *Rect, BOOLEAN *Held);
VOID ButtonDrawSurface(SDL_Renderer *Renderer, CONST SDL_FRect *Rect, BOOLEAN Primary, BOOLEAN Enabled, BOOLEAN Hovered, BOOLEAN Pressed);
