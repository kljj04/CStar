// CStar/Source/CStar.c
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#include <Types.h>
#include <SDL3/SDL.h>
#include <UI/Layout.h>
#include <UI/Modal.h>
#include <Config/Settings.h>

INT32 main(VOID)
{
    SDL_Window   *Window   = NULLPTR;
    SDL_Renderer *Renderer = NULLPTR;
    BOOLEAN       Running  = TRUE;
    INT32         Result   = 1;
    SDL_Event     Event;

    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_Log("%s", SDL_GetError());
        return 1;
    }

    CSTAR_SETTINGS Settings = SettingsLoad();

    Window = SDL_CreateWindow("CStar", Settings.Width, Settings.Height, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);

    if (!Window)
    {
        SDL_Log("%s", SDL_GetError());
        goto CleanupSDL;
    }

    SDL_SetWindowMinimumSize(Window, 640, 480);

    Renderer = SDL_CreateRenderer(Window, "opengl");

    if (!Renderer)
    {
        SDL_Log("%s", SDL_GetError());
        goto CleanupWindow;
    }

    if (!SDL_SetRenderVSync(Renderer, Settings.VSync ? 1 : 0))
    {
        SDL_Log("Could not set VSync: %s", SDL_GetError());
    }

    LayoutInit(Renderer);

    SDL_Log("Video Driver: %s", SDL_GetCurrentVideoDriver());
    SDL_Log("Renderer: %s", SDL_GetRendererName(Renderer));
    SDL_Log("Display Scale: %.2f", SDL_GetWindowDisplayScale(Window));
    SDL_Log("Pixel Density: %.2f", SDL_GetWindowPixelDensity(Window));

    while (Running)
    {
        INT32 OutputWidth;
        INT32 OutputHeight;

        while (SDL_PollEvent(&Event))
        {
            if (Event.type == SDL_EVENT_QUIT || (Event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && SDL_GetWindowFromEvent(&Event) == Window))
            {
                Running = FALSE;
                break;
            }

            if (ModalHandleEvent(&Event) || SDL_GetWindowFromEvent(&Event) != Window)
            {
                continue;
            }

            if (Event.type == SDL_EVENT_MOUSE_MOTION || Event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || Event.type == SDL_EVENT_MOUSE_BUTTON_UP)
            {
                if (!SDL_ConvertEventToRenderCoordinates(Renderer, &Event))
                {
                    continue;
                }
            }

            if (SDL_GetCurrentRenderOutputSize(Renderer, &OutputWidth, &OutputHeight))
            {
                LayoutResize((FLOAT32) OutputWidth, (FLOAT32) OutputHeight);
                LayoutHandleEvent(&Event);
            }
        }

        if (!Running)
        {
            break;
        }

        ModalRender();

        if (!SDL_GetCurrentRenderOutputSize(Renderer, &OutputWidth, &OutputHeight))
        {
            SDL_Delay(16);
            continue;
        }

        LayoutResize((FLOAT32) OutputWidth, (FLOAT32) OutputHeight);
        LayoutRender(Renderer);

        SDL_RenderPresent(Renderer);
    }

    Result = 0;

    LayoutDestroy();
    SDL_DestroyRenderer(Renderer);

CleanupWindow:
    SDL_DestroyWindow(Window);

CleanupSDL:
    SDL_Quit();

    return Result;
}