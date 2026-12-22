// CStar/Source/UI/Components/Checkbox.c
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#include <UI/Components/Checkbox.h>
#include <UI/Theme.h>
#include <UI/Components/Button.h>

BOOLEAN CheckboxToggleAt(CONST SDL_FRect *Bounds, CONST SDL_FPoint *Point, BOOLEAN *Checked)
{
    if (!SDL_PointInRectFloat(Point, Bounds))
    {
        return FALSE;
    }

    *Checked = !*Checked;
    return TRUE;
}

VOID CheckboxDraw(SDL_Renderer *Renderer, CONST SDL_FRect *Bounds, BOOLEAN Checked, TTF_Text *Mark)
{
    SDL_FRect Inner = {Bounds->x + 1.0f, Bounds->y + 1.0f, Bounds->w - 2.0f, Bounds->h - 2.0f};

    SDL_SetRenderDrawColor(Renderer, THEME_BORDER);
    ButtonFillRounded(Renderer, Bounds, 4.0f);

    SDL_Color Fill = Checked ? (SDL_Color) {THEME_ACCENT} : (SDL_Color) {THEME_SIDEBAR};

    SDL_SetRenderDrawColor(Renderer, Fill.r, Fill.g, Fill.b, Fill.a);
    ButtonFillRounded(Renderer, &Inner, 3.0f);

    INT32 Width;
    INT32 Height;

    if (Checked && Mark && TTF_GetTextSize(Mark, &Width, &Height))
    {
        FontDraw(Mark, Bounds->x + (Bounds->w - (FLOAT32) Width) * 0.5f, Bounds->y + (Bounds->h - (FLOAT32) Height) * 0.5f);
    }
}
