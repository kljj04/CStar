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

        return X >= Position - SPLITTER_HIT_SIZE && X <= Position + SPLITTER_HIT_SIZE && Y >= Bounds->y && Y <= Bounds->y + Bounds->h;
    }

    FLOAT32 Position = Bounds->y + Splitter->Position;

    return Y >= Position - SPLITTER_HIT_SIZE && Y <= Position + SPLITTER_HIT_SIZE && X >= Bounds->x && X <= Bounds->x + Bounds->w;
}

VOID SplitterInit(SPLITTER *Splitter, FLOAT32 Position, FLOAT32 MinPosition, FLOAT32 MaxPosition, BOOLEAN Vertical)
{
    Splitter->MinPosition    = MinPosition;
    Splitter->MaxPosition    = SDL_max(MinPosition, MaxPosition);
    Splitter->Position       = SplitterClampPosition(Splitter, Position);
    Splitter->DragOffset     = 0.0f;
    Splitter->Vertical       = Vertical;
    Splitter->Hovered        = FALSE;
    Splitter->Dragging       = FALSE;
    Splitter->PointerOutside = FALSE;
}

VOID SplitterCancelDrag(SPLITTER *Splitter)
{
    if (Splitter->Dragging)
    {
        SDL_Log("[Splitter] Cancelling drag");

        if (!SDL_CaptureMouse(FALSE))
        {
            SDL_Log("[Splitter] Capture release failed: %s", SDL_GetError());
        }

        Splitter->Dragging = FALSE;
    }

    Splitter->Hovered = FALSE;
}

BOOLEAN SplitterHandleEvent(SPLITTER *Splitter, CONST SDL_Event *Event, CONST SDL_FRect *Bounds)
{
    if (Splitter->Dragging)
    {
        switch (Event->type)
        {
            case SDL_EVENT_MOUSE_MOTION:
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP:
            case SDL_EVENT_WINDOW_MOUSE_ENTER:
            case SDL_EVENT_WINDOW_MOUSE_LEAVE:
            case SDL_EVENT_WINDOW_FOCUS_GAINED:
            case SDL_EVENT_WINDOW_FOCUS_LOST:
            {
                SDL_Window     *Window   = SDL_GetWindowFromEvent(Event);
                SDL_WindowFlags Flags    = Window ? SDL_GetWindowFlags(Window) : 0;
                BOOLEAN         Captured = (Flags & SDL_WINDOW_MOUSE_CAPTURE) != 0;

                SDL_Log("[Splitter] Event=0x%X Captured=%d Outside=%d", (UINT32) Event->type, (INT32) Captured, (INT32) Splitter->PointerOutside);

                break;
            }

            default:
            {
                break;
            }
        }
    }

    switch (Event->type)
    {
        case SDL_EVENT_MOUSE_MOTION:
        {
            FLOAT32 X = Event->motion.x;
            FLOAT32 Y = Event->motion.y;

            if (Splitter->Dragging)
            {
                SDL_Log("[Splitter] Motion X=%.2f Y=%.2f EventState=0x%X MouseState=0x%X", X, Y, (UINT32) Event->motion.state, (UINT32) SDL_GetMouseState(NULLPTR, NULLPTR));
            }

            if (Splitter->Dragging && !Splitter->PointerOutside && SDL_GetMouseFocus() == SDL_GetWindowFromEvent(Event) && !(Event->motion.state & SDL_BUTTON_LMASK) && !(SDL_GetMouseState(NULLPTR, NULLPTR) & SDL_BUTTON_LMASK))
            {
                SDL_Log("[Splitter] Drag cancelled by mouse state");

                SplitterCancelDrag(Splitter);
            }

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

            Splitter->DragOffset     = Position - Splitter->Position;
            Splitter->Dragging       = TRUE;
            Splitter->PointerOutside = FALSE;
            Splitter->Hovered        = TRUE;

            SDL_Log("[Splitter] Drag started: Driver=%s X=%.2f Y=%.2f", SDL_GetCurrentVideoDriver(), X, Y);

            if (!SDL_CaptureMouse(TRUE))
            {
                SDL_Log("[Splitter] Mouse capture failed: %s", SDL_GetError());
            }
            else
            {
                SDL_Window     *Window = SDL_GetWindowFromEvent(Event);
                SDL_WindowFlags Flags  = Window ? SDL_GetWindowFlags(Window) : 0;

                SDL_Log("[Splitter] Capture requested: Captured=%d", (INT32) ((Flags & SDL_WINDOW_MOUSE_CAPTURE) != 0));
            }

            return TRUE;
        }

        case SDL_EVENT_MOUSE_BUTTON_UP:
        {
            if (Event->button.button != SDL_BUTTON_LEFT || !Splitter->Dragging)
            {
                return FALSE;
            }

            SDL_Log("[Splitter] Left button released");

            SplitterCancelDrag(Splitter);
            Splitter->Hovered = SplitterHitTest(Splitter, Bounds, Event->button.x, Event->button.y);

            return TRUE;
        }

        case SDL_EVENT_WINDOW_MOUSE_ENTER:
        {
            SDL_Log("[Splitter] Mouse entered window");

            Splitter->PointerOutside = FALSE;

            return FALSE;
        }

        case SDL_EVENT_WINDOW_MOUSE_LEAVE:
        {
            SDL_Log("[Splitter] Mouse left window: Dragging=%d", (INT32) Splitter->Dragging);

            Splitter->PointerOutside = TRUE;

            if (!Splitter->Dragging)
            {
                Splitter->Hovered = FALSE;
            }

            return FALSE;
        }

        case SDL_EVENT_WINDOW_FOCUS_LOST:
        {
            SDL_Log("[Splitter] Window focus lost: Dragging=%d", (INT32) Splitter->Dragging);

            if (!Splitter->Dragging)
            {
                Splitter->Hovered = FALSE;
            }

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