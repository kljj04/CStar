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
    INT32 Width  = (INT32) SDL_roundf(Rect->w);
    INT32 Height = (INT32) SDL_roundf(Rect->h);
    FLOAT32 X    = SDL_roundf(Rect->x);
    FLOAT32 Y    = SDL_roundf(Rect->y);

    if (Width <= 0 || Height <= 0)
    {
        return;
    }

    Radius = SDL_clamp(Radius, 0.0f, (FLOAT32) SDL_min(Width, Height) * 0.5f);

    if (Radius == 0.0f)
    {
        SDL_RenderFillRect(Renderer, Rect);
        return;
    }

    SDL_Color     Color = {255, 255, 255, 255};
    SDL_BlendMode Blend = SDL_BLENDMODE_NONE;
    INT32         Corners = (INT32) SDL_ceilf(Radius);

    SDL_GetRenderDrawColor(Renderer, &Color.r, &Color.g, &Color.b, &Color.a);
    SDL_GetRenderDrawBlendMode(Renderer, &Blend);
    SDL_SetRenderDrawBlendMode(Renderer, SDL_BLENDMODE_BLEND);

    if (Height > Corners * 2)
    {
        SDL_FRect Center = {X, Y + (FLOAT32) Corners, (FLOAT32) Width, (FLOAT32) (Height - Corners * 2)};

        SDL_RenderFillRect(Renderer, &Center);
    }

    for (INT32 Row = 0; Row < Corners; Row++)
    {
        FLOAT32 Insets[4];

        for (INT32 Sample = 0; Sample < 4; Sample++)
        {
            FLOAT32 Delta = SDL_max(0.0f, Radius - (FLOAT32) Row - ((FLOAT32) Sample + 0.5f) * 0.25f);
            Insets[Sample] = Radius - SDL_sqrtf(SDL_max(0.0f, Radius * Radius - Delta * Delta));
        }

        INT32 Bottom = Height - Row - 1;
        INT32 Solid  = (INT32) SDL_ceilf(Insets[0]);

        if (Width > Solid * 2)
        {
            SDL_FRect TopBand = {X + (FLOAT32) Solid, Y + (FLOAT32) Row, (FLOAT32) (Width - Solid * 2), 1.0f};
            SDL_FRect BottomBand = {TopBand.x, Y + (FLOAT32) Bottom, TopBand.w, 1.0f};

            SDL_SetRenderDrawColor(Renderer, Color.r, Color.g, Color.b, Color.a);
            SDL_RenderFillRect(Renderer, &TopBand);

            if (Bottom != Row)
            {
                SDL_RenderFillRect(Renderer, &BottomBand);
            }
        }

        for (INT32 Column = (INT32) Insets[3]; Column < Solid && Column <= (Width - 1) / 2; Column++)
        {
            INT32   Right    = Width - Column - 1;
            FLOAT32 Coverage = 0.0f;

            for (INT32 Sample = 0; Sample < 4; Sample++)
            {
                FLOAT32 LeftEdge  = SDL_max((FLOAT32) Column, Insets[Sample]);
                FLOAT32 RightEdge = SDL_min((FLOAT32) Column + 1.0f, (FLOAT32) Width - Insets[Sample]);

                Coverage += SDL_max(0.0f, RightEdge - LeftEdge) * 0.25f;
            }

            UINT8 Alpha = (UINT8) SDL_roundf((FLOAT32) Color.a * Coverage);

            if (Alpha == 0)
            {
                continue;
            }

            SDL_FPoint Points[4];
            INT32 Count = 0;

            Points[Count++] = (SDL_FPoint) {X + (FLOAT32) Column, Y + (FLOAT32) Row};

            if (Right != Column)
            {
                Points[Count++] = (SDL_FPoint) {X + (FLOAT32) Right, Y + (FLOAT32) Row};
            }

            if (Bottom != Row)
            {
                Points[Count++] = (SDL_FPoint) {X + (FLOAT32) Column, Y + (FLOAT32) Bottom};

                if (Right != Column)
                {
                    Points[Count++] = (SDL_FPoint) {X + (FLOAT32) Right, Y + (FLOAT32) Bottom};
                }
            }

            SDL_SetRenderDrawColor(Renderer, Color.r, Color.g, Color.b, Alpha);
            SDL_RenderPoints(Renderer, Points, Count);
        }
    }

    SDL_SetRenderDrawColor(Renderer, Color.r, Color.g, Color.b, Color.a);
    SDL_SetRenderDrawBlendMode(Renderer, Blend);
}

BOOLEAN ButtonIsHovered(SDL_Renderer *Renderer, CONST SDL_FRect *Rect, BOOLEAN *Held)
{
    SDL_FPoint           Point;
    SDL_MouseButtonFlags Buttons = SDL_GetMouseState(&Point.x, &Point.y);

    *Held = (Buttons & SDL_BUTTON_LMASK) != 0;

    return SDL_GetMouseFocus() == SDL_GetRenderWindow(Renderer) && SDL_RenderCoordinatesFromWindow(Renderer, Point.x, Point.y, &Point.x, &Point.y) && SDL_PointInRectFloat(&Point, Rect);
}

VOID ButtonDrawSurface(SDL_Renderer *Renderer, CONST SDL_FRect *Rect, BOOLEAN Primary, BOOLEAN Enabled, BOOLEAN Hovered, BOOLEAN Pressed)
{
    SDL_Color Border = {73, 75, 80, 255};
    SDL_Color Fill   = {51, 51, 51, 255};

    if (!Enabled)
    {
        Border = (SDL_Color) {60, 61, 64, 255};
        Fill   = (SDL_Color) {41, 42, 44, 255};
    }
    else if (Primary)
    {
        Border = (SDL_Color) {75, 144, 217, 255};
        Fill   = Pressed ? (SDL_Color) {24, 79, 140, 255} : Hovered ? (SDL_Color) {49, 121, 201, 255} : (SDL_Color) {35, 101, 175, 255};
    }
    else if (Hovered || Pressed)
    {
        Fill   = Pressed ? (SDL_Color) {43, 46, 51, 255} : (SDL_Color) {64, 67, 73, 255};
    }

    if (Enabled && (Hovered || Pressed))
    {
        SDL_SetRenderDrawColor(Renderer, Fill.r, Fill.g, Fill.b, Fill.a);
        ButtonFillRounded(Renderer, Rect, 6.0f);
        return;
    }

    SDL_FRect Inner = {Rect->x + 1.0f, Rect->y + 1.0f, Rect->w - 2.0f, Rect->h - 2.0f};

    SDL_SetRenderDrawColor(Renderer, Border.r, Border.g, Border.b, Border.a);
    ButtonFillRounded(Renderer, Rect, 6.0f);
    SDL_SetRenderDrawColor(Renderer, Fill.r, Fill.g, Fill.b, Fill.a);
    ButtonFillRounded(Renderer, &Inner, 5.0f);
}
