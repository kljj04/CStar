// CStar/Source/UI/Components/Scrollbar.c
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#include <UI/Components/Scrollbar.h>
#include <UI/Theme.h>

FLOAT32 ScrollbarClamp(FLOAT32 Offset, FLOAT32 ViewHeight, FLOAT32 ContentHeight)
{
    return SDL_clamp(Offset, 0.0f, SDL_max(0.0f, ContentHeight - ViewHeight));
}

STATIC FLOAT32 ScrollbarThumbHeight(CONST SDL_FRect *Track, FLOAT32 ContentHeight)
{
    return SDL_clamp(Track->h * Track->h / ContentHeight, SDL_min(20.0f, Track->h), Track->h);
}

FLOAT32 ScrollbarPositionAt(CONST SDL_FRect *Track, FLOAT32 Y, FLOAT32 ContentHeight)
{
    if (Track->h <= 0.0f || ContentHeight <= Track->h)
    {
        return 0.0f;
    }

    FLOAT32 ThumbHeight = ScrollbarThumbHeight(Track, ContentHeight);
    FLOAT32 Travel      = Track->h - ThumbHeight;

    if (Travel <= 0.0f)
    {
        return 0.0f;
    }

    return ScrollbarClamp((Y - Track->y - ThumbHeight * 0.5f) / Travel * (ContentHeight - Track->h), Track->h, ContentHeight);
}

BOOLEAN ScrollbarDragEvent(SCROLLBAR_DRAG *Drag, CONST SDL_Event *Event, CONST SDL_FRect *Track, FLOAT32 ContentHeight, FLOAT32 *Offset)
{
    if (Track->h <= 0.0f || ContentHeight <= Track->h)
    {
        Drag->Dragging = FALSE;
        return FALSE;
    }

    FLOAT32 ThumbHeight = ScrollbarThumbHeight(Track, ContentHeight);
    FLOAT32 Travel      = Track->h - ThumbHeight;

    if (Travel <= 0.0f)
    {
        Drag->Dragging = FALSE;
        return FALSE;
    }

    FLOAT32 Range = ContentHeight - Track->h;

    if (Event->type == SDL_EVENT_MOUSE_BUTTON_DOWN && Event->button.button == SDL_BUTTON_LEFT)
    {
        SDL_FPoint Point = {Event->button.x, Event->button.y};

        if (SDL_PointInRectFloat(&Point, Track))
        {
            FLOAT32 ThumbTop = Track->y + ScrollbarClamp(*Offset, Track->h, ContentHeight) / Range * Travel;
            FLOAT32 Grab     = Point.y - ThumbTop;

            Drag->Grab     = Grab >= 0.0f && Grab < ThumbHeight ? Grab : ThumbHeight * 0.5f;
            Drag->Dragging = TRUE;
            *Offset        = ScrollbarClamp((Point.y - Track->y - Drag->Grab) / Travel * Range, Track->h, ContentHeight);
            return TRUE;
        }
    }
    else if (Drag->Dragging && Event->type == SDL_EVENT_MOUSE_MOTION)
    {
        *Offset = ScrollbarClamp((Event->motion.y - Track->y - Drag->Grab) / Travel * Range, Track->h, ContentHeight);
        return TRUE;
    }
    else if (Drag->Dragging && Event->type == SDL_EVENT_MOUSE_BUTTON_UP && Event->button.button == SDL_BUTTON_LEFT)
    {
        Drag->Dragging = FALSE;
        return TRUE;
    }

    return FALSE;
}

VOID ScrollbarDraw(SDL_Renderer *Renderer, CONST SDL_FRect *Track, FLOAT32 Offset, FLOAT32 ContentHeight)
{
    if (Track->h <= 0.0f || ContentHeight <= Track->h)
    {
        return;
    }

    FLOAT32 ThumbHeight = ScrollbarThumbHeight(Track, ContentHeight);
    FLOAT32 Ratio       = ScrollbarClamp(Offset, Track->h, ContentHeight) / (ContentHeight - Track->h);
    SDL_FRect Thumb     = {Track->x, Track->y + Ratio * (Track->h - ThumbHeight), Track->w, ThumbHeight};

    SDL_SetRenderDrawColor(Renderer, THEME_EDITOR);
    SDL_RenderFillRect(Renderer, Track);
    SDL_SetRenderDrawColor(Renderer, THEME_SCROLL_THUMB);
    SDL_RenderFillRect(Renderer, &Thumb);
}
