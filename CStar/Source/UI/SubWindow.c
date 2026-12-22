// CStar/Source/UI/SubWindow.c
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#include <UI/SubWindow.h>

BOOLEAN SubWindowCreate(SUB_WINDOW *SubWindow, CONST CHAR8 *Title, INT32 Width, INT32 Height, INT32 MinWidth, INT32 MinHeight)
{
    SubWindow->Window = SDL_CreateWindow(Title, Width, Height, SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);

    if (!SubWindow->Window)
    {
        return FALSE;
    }

    SDL_SetWindowMinimumSize(SubWindow->Window, MinWidth, MinHeight);
    SubWindow->Renderer = SDL_CreateRenderer(SubWindow->Window, "opengl");

    if (SubWindow->Renderer)
    {
        SubWindow->TextEngine = TTF_CreateRendererTextEngine(SubWindow->Renderer);
    }

    if (!SubWindow->TextEngine)
    {
        SDL_Log("Could not initialize subwindow: %s", SDL_GetError());
        SubWindowDestroy(SubWindow);
        return FALSE;
    }

    return TRUE;
}

VOID SubWindowDestroy(SUB_WINDOW *SubWindow)
{
    if (SubWindow->TextEngine)
    {
        TTF_DestroyRendererTextEngine(SubWindow->TextEngine);
    }

    if (SubWindow->Renderer)
    {
        SDL_DestroyRenderer(SubWindow->Renderer);
    }

    if (SubWindow->Window)
    {
        SDL_DestroyWindow(SubWindow->Window);
    }

    *SubWindow = (SUB_WINDOW) {0};
}
