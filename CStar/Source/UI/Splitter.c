// CStar/Source/UI/Splitter.c
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#include <Types.h>
#include <UI/Theme.h>
#include <UI/Splitter.h>

#define SPLITTER_HIT_SIZE  4.0f
#define SPLITTER_LINE_SIZE 1.0f

STATIC FLOAT32 SplitterClampPosition(CONST SPLITTER *Splitter, FLOAT32 Position)
{
    return SDL_clamp(Position, Splitter->MinPosition, Splitter->MaxPosition);
}

STATIC BOOLEAN SplitterHitTest(CONST SPLITTER *Splitter, CONST SDL_FRect *Bounds, FLOAT32 X, FLOAT32 Y)
{
    if (Splitter->Vertical)
    {
        FLOAT32 Position = Bounds->x + Splitter->Position;

        return X >= Position - SPLITTER_HIT_SIZE &&
               X <= Position + SPLITTER_HIT_SIZE &&
               Y >= Bounds->y &&
               Y <= Bounds->y + Bounds->h;
    }

    FLOAT32 Position = Bounds->y + Splitter->Position;

    return Y >= Position - SPLITTER_HIT_SIZE &&
           Y <= Position + SPLITTER_HIT_SIZE &&
           X >= Bounds->x &&
           X <= Bounds->x + Bounds->w;
}

VOID SplitterInit(SPLITTER *Splitter, FLOAT32 Position, FLOAT32 MinPosition, FLOAT32 MaxPosition, BOOLEAN Vertical)
{
    Splitter->MinPosition = MinPosition;
    Splitter->MaxPosition = SDL_max(MinPosition, MaxPosition);
    Splitter->Position    = SplitterClampPosition(Splitter, Position);
    Splitter->DragOffset  = 0.0f;
    Splitter->Vertical    = Vertical;
    Splitter->Hovered     = FALSE;
    Splitter->Dragging    = FALSE;
}

BOOLEAN SplitterHandleEvent(SPLITTER *Splitter, CONST SDL_Event *Event, CONST SDL_FRect *Bounds)
{
    switch (Event->type)
    {
        case SDL_EVENT_MOUSE_MOTION:
        {
            FLOAT32 X = Event->motion.x;
            FLOAT32 Y = Event->motion.y;

            if (Splitter->Dragging)
            {
                FLOAT32 Position = Splitter->Vertical ? X - Bounds->x : Y - Bounds->y;

                Splitter->Position = SplitterClampPosition(Splitter, Position - Splitter->DragOffset);
                Splitter->Hovered  = TRUE;

                return TRUE;
            }

            Splitter->Hovered = SplitterHitTest(Splitter, Bounds, X, Y);

            return Splitter->Hovered;
        }

        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        {
            if (Event->button.button != SDL_BUTTON_LEFT)
            {
                return FALSE;
            }

            FLOAT32 X = Event->button.x;
            FLOAT32 Y = Event->button.y;

            if (!SplitterHitTest(Splitter, Bounds, X, Y))
            {
                return FALSE;
            }

            FLOAT32 Position = Splitter->Vertical ? X - Bounds->x : Y - Bounds->y;

            Splitter->DragOffset = Position - Splitter->Position;
            Splitter->Dragging   = TRUE;
            Splitter->Hovered    = TRUE;

            return TRUE;
        }

        case SDL_EVENT_MOUSE_BUTTON_UP:
        {
            if (Event->button.button != SDL_BUTTON_LEFT || !Splitter->Dragging)
            {
                return FALSE;
            }

            Splitter->Dragging = FALSE;
            Splitter->Hovered  = SplitterHitTest(Splitter, Bounds, Event->button.x, Event->button.y);

            return TRUE;
        }

        case SDL_EVENT_WINDOW_FOCUS_LOST:
        {
            Splitter->Dragging = FALSE;
            Splitter->Hovered  = FALSE;

            return FALSE;
        }

        case SDL_EVENT_WINDOW_MOUSE_LEAVE:
        {
            Splitter->Hovered = FALSE;

            return FALSE;
        }

        default:
        {
            return FALSE;
        }
    }
}

VOID SplitterRender(CONST SPLITTER *Splitter, SDL_Renderer *Renderer, CONST SDL_FRect *Bounds)
{
    SDL_FRect Rect;
    UINT8     R;
    UINT8     G;
    UINT8     B;
    UINT8     A;

    SDL_GetRenderDrawColor(Renderer, &R, &G, &B, &A);

    if (Splitter->Vertical)
    {
        Rect.x = Bounds->x + Splitter->Position;
        Rect.y = Bounds->y;
        Rect.w = SPLITTER_LINE_SIZE;
        Rect.h = Bounds->h;
    }
    else
    {
        Rect.x = Bounds->x;
        Rect.y = Bounds->y + Splitter->Position;
        Rect.w = Bounds->w;
        Rect.h = SPLITTER_LINE_SIZE;
    }

    if (Splitter->Dragging)
    {
        SDL_SetRenderDrawColor(Renderer, THEME_ACCENT);
    }
    else if (Splitter->Hovered)
    {
        SDL_SetRenderDrawColor(Renderer, THEME_ACCENT);
    }
    else
    {
        SDL_SetRenderDrawColor(Renderer, THEME_BORDER);
    }

    SDL_RenderFillRect(Renderer, &Rect);
    SDL_SetRenderDrawColor(Renderer, R, G, B, A);
}