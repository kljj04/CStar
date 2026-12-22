// CStar/Include/UI/Components/Scrollbar.h
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#pragma once

#include <Types.h>
#include <SDL3/SDL.h>

typedef struct
{
    FLOAT32 Grab;
    BOOLEAN Dragging;
} SCROLLBAR_DRAG;

BOOLEAN ScrollbarDragEvent(SCROLLBAR_DRAG *Drag, CONST SDL_Event *Event, CONST SDL_FRect *Track, FLOAT32 ContentHeight, FLOAT32 *Offset);
FLOAT32 ScrollbarClamp(FLOAT32 Offset, FLOAT32 ViewHeight, FLOAT32 ContentHeight);
FLOAT32 ScrollbarPositionAt(CONST SDL_FRect *Track, FLOAT32 Y, FLOAT32 ContentHeight);
VOID    ScrollbarDraw(SDL_Renderer *Renderer, CONST SDL_FRect *Track, FLOAT32 Offset, FLOAT32 ContentHeight);
