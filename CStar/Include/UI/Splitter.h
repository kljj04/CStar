// CStar/Include/UI/Splitter.h
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#pragma once

#include <Types.h>
#include <SDL3/SDL.h>

typedef struct
{
    FLOAT32 Position;
    FLOAT32 MinPosition;
    FLOAT32 MaxPosition;
    FLOAT32 DragOffset;
    BOOLEAN Vertical;
    BOOLEAN Hovered;
    BOOLEAN Dragging;
    BOOLEAN PointerOutside;
} SPLITTER;

VOID    SplitterInit(SPLITTER *Splitter, FLOAT32 Position, FLOAT32 MinPosition, FLOAT32 MaxPosition, BOOLEAN Vertical);
BOOLEAN SplitterHandleEvent(SPLITTER *Splitter, CONST SDL_Event *Event, CONST SDL_FRect *Bounds);
VOID    SplitterCancelDrag(SPLITTER *Splitter);
VOID    SplitterRender(CONST SPLITTER *Splitter, SDL_Renderer *Renderer, CONST SDL_FRect *Bounds);
VOID    SplitterSetPosition(SPLITTER *Splitter, FLOAT32 Position);
VOID    SplitterSetRange(SPLITTER *Splitter, FLOAT32 MinPosition, FLOAT32 MaxPosition);
FLOAT32 SplitterGetPosition(CONST SPLITTER *Splitter);
BOOLEAN SplitterIsDragging(CONST SPLITTER *Splitter);