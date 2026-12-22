// CStar/Source/UI/Components/Dropdown.c
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#include <UI/Components/Dropdown.h>
#include <UI/Theme.h>
#include <UI/Components/Button.h>

VOID DropdownDraw(SDL_Renderer *Renderer, CONST SDL_FRect *Rect, CONST SDL_FRect *Row, BOOLEAN Hovered)
{
    SDL_BlendMode Blend = SDL_BLENDMODE_NONE;

    SDL_GetRenderDrawBlendMode(Renderer, &Blend);
    SDL_SetRenderDrawBlendMode(Renderer, SDL_BLENDMODE_BLEND);

    for (INT32 Spread = 4; Spread > 0; Spread--)
    {
        FLOAT32 Margin  = (FLOAT32) Spread;
        SDL_FRect Shade = {Rect->x - Margin, Rect->y - Margin, Rect->w + 2.0f * Margin, Rect->h + 2.0f * Margin};

        SDL_SetRenderDrawColor(Renderer, 0, 0, 0, 15);
        ButtonFillRounded(Renderer, &Shade, 8.0f + Margin);
    }

    SDL_SetRenderDrawBlendMode(Renderer, Blend);

    SDL_SetRenderDrawColor(Renderer, THEME_BORDER);
    ButtonFillRounded(Renderer, Rect, 8.0f);

    SDL_FRect Inside = {Rect->x + 1.0f, Rect->y + 1.0f, Rect->w - 2.0f, Rect->h - 2.0f};

    SDL_SetRenderDrawColor(Renderer, THEME_SIDEBAR);
    ButtonFillRounded(Renderer, &Inside, 7.0f);

    if (Hovered)
    {
        SDL_SetRenderDrawColor(Renderer, THEME_SELECTION);
        ButtonFillRounded(Renderer, Row, 4.0f);
    }
}
