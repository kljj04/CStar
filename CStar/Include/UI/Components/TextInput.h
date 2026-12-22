// CStar/Include/UI/Components/TextInput.h
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#pragma once

#include <Types.h>
#include <SDL3/SDL.h>

BOOLEAN TextInputEdit(CHAR8 *Buffer, USIZE Capacity, CONST SDL_Event *Event);
VOID    TextInputDraw(SDL_Renderer *Renderer, CONST SDL_FRect *Bounds, BOOLEAN Focused);
