// CStar/Source/UI/Components/Button.c
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#include <UI/Components/Button.h>

VOID ButtonDrawLabel(TTF_Text *Text, FLOAT32 X, CONST SDL_FRect *Rect)
{
    INT32 Height;

    if (Text && TTF_GetTextSize(Text, NULLPTR, &Height))
    {
        FontDraw(Text, X, Rect->y + (Rect->h - (FLOAT32) Height) * 0.5f);
    }
}

VOID ButtonFillRounded(SDL_Renderer *Renderer, CONST SDL_FRect *Rect, FLOAT32 Radius)
{
    Radius = SDL_clamp(Radius, 0.0f, SDL_min(Rect->w, Rect->h) * 0.5f);

    for (INT32 Row = 0; Row < (INT32) Rect->h; Row++)
    {
        FLOAT32 Center = (FLOAT32) Row + 0.5f;
        FLOAT32 Edge   = SDL_min(Center, Rect->h - Center);
        FLOAT32 Delta  = SDL_max(0.0f, Radius - Edge);
        FLOAT32 Inset  = Radius - SDL_sqrtf(Radius * Radius - Delta * Delta);
        SDL_FRect Band = {Rect->x + Inset, Rect->y + (FLOAT32) Row, Rect->w - 2.0f * Inset, 1.0f};

        SDL_RenderFillRect(Renderer, &Band);
    }
}
