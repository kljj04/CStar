// CStar/Source/Graphics/Icon.c
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#include <Graphics/Icon.h>
#include <UI/Theme.h>

#include <SDL3_image/SDL_image.h>

#define ICON_FOLDER_SIZE 24
#define ICON_MENU_SIZE   20

STATIC SDL_Texture *FolderTexture;
STATIC SDL_Texture *MoreTexture;
STATIC SDL_Texture *SettingsTexture;

STATIC SDL_Texture *IconLoad(SDL_Renderer *Renderer, CONST CHAR8 *Path, INT32 Size)
{
    CHAR8 *Svg = SDL_LoadFile(Path, NULLPTR);

    if (!Svg)
    {
        SDL_Log("Could not read icon %s: %s", Path, SDL_GetError());
        return NULLPTR;
    }

    CHAR8       *Tinted = NULLPTR;
    CONST CHAR8 *Color  = SDL_strstr(Svg, "currentColor");

    if (Color)
    {
        SDL_asprintf(&Tinted, "%.*s" THEME_ICON_COLOR "%s", (INT32) (Color - Svg), Svg, Color + sizeof("currentColor") - 1);
    }

    CONST CHAR8 *Data    = Tinted ? Tinted : Svg;
    SDL_IOStream *Source = SDL_IOFromConstMem(Data, SDL_strlen(Data));
    SDL_Texture  *Result = NULLPTR;

    if (Source)
    {
        SDL_Surface *Surface = IMG_LoadSizedSVG_IO(Source, Size, Size);

        if (Surface)
        {
            Result = SDL_CreateTextureFromSurface(Renderer, Surface);
            SDL_DestroySurface(Surface);
        }

        SDL_CloseIO(Source);
    }

    if (!Result)
    {
        SDL_Log("Could not load icon %s: %s", Path, SDL_GetError());
    }

    SDL_free(Tinted);
    SDL_free(Svg);
    return Result;
}

STATIC VOID IconDraw(SDL_Renderer *Renderer, SDL_Texture *Texture, FLOAT32 X, FLOAT32 Y, FLOAT32 Size)
{
    if (Texture)
    {
        SDL_FRect Rect = {SDL_roundf(X), SDL_roundf(Y), Size, Size};

        SDL_RenderTexture(Renderer, Texture, NULLPTR, &Rect);
    }
}

VOID IconInit(SDL_Renderer *Renderer)
{
    FolderTexture   = IconLoad(Renderer, "CStar/Assets/Icons/FolderIcons/folder-c.svg", ICON_FOLDER_SIZE);
    MoreTexture     = IconLoad(Renderer, "CStar/Assets/Icons/UIIcons/ellipsis-vertical.svg", ICON_MENU_SIZE);
    SettingsTexture = IconLoad(Renderer, "CStar/Assets/Icons/UIIcons/settings.svg", ICON_MENU_SIZE);
}

VOID IconDrawFolder(SDL_Renderer *Renderer, FLOAT32 X, FLOAT32 Y)
{
    IconDraw(Renderer, FolderTexture, X, Y, ICON_FOLDER_SIZE);
}

VOID IconDrawMore(SDL_Renderer *Renderer, FLOAT32 X, FLOAT32 Y)
{
    IconDraw(Renderer, MoreTexture, X, Y, ICON_MENU_SIZE);
}

VOID IconDrawSettings(SDL_Renderer *Renderer, FLOAT32 X, FLOAT32 Y)
{
    IconDraw(Renderer, SettingsTexture, X, Y, ICON_MENU_SIZE);
}

VOID IconDestroy(VOID)
{
    SDL_DestroyTexture(FolderTexture);
    SDL_DestroyTexture(MoreTexture);
    SDL_DestroyTexture(SettingsTexture);
    FolderTexture   = NULLPTR;
    MoreTexture     = NULLPTR;
    SettingsTexture = NULLPTR;
}
