// CStar/Source/CStar.c
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#include <Types.h>
#include <SDL3/SDL.h>
#include <UI/Layout.h>
#include <UI/Explorer.h>
#include <UI/Modal.h>
#include <UI/SettingsWindow.h>
#include <Config/Settings.h>

STATIC BOOLEAN CStarNeedsRender(CONST SDL_Event *Event)
{
    switch (Event->type)
    {
        case SDL_EVENT_WINDOW_SHOWN:
        case SDL_EVENT_WINDOW_EXPOSED:
        case SDL_EVENT_WINDOW_RESIZED:
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        case SDL_EVENT_WINDOW_RESTORED:
        case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
        case SDL_EVENT_WINDOW_FOCUS_GAINED:
        case SDL_EVENT_WINDOW_FOCUS_LOST:
        case SDL_EVENT_WINDOW_MOUSE_ENTER:
        case SDL_EVENT_WINDOW_MOUSE_LEAVE:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
        case SDL_EVENT_TEXT_EDITING:
        case SDL_EVENT_TEXT_INPUT:
        case SDL_EVENT_MOUSE_MOTION:
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
        case SDL_EVENT_MOUSE_WHEEL:
            return TRUE;

        default:
            return FALSE;
    }
}

INT32 main(VOID)
{
    SDL_Window   *Window   = NULLPTR;
    SDL_Renderer *Renderer = NULLPTR;
    BOOLEAN       Running  = TRUE;
    INT32         Result   = 1;
    SDL_Event     Event;

    SDL_SetHint(SDL_HINT_IME_IMPLEMENTED_UI, "composition");
    SDL_SetHint(SDL_HINT_QUIT_ON_LAST_WINDOW_CLOSE, "0");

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

    BOOLEAN NeedsRender = TRUE;
    BOOLEAN AnimationFrame = FALSE;

    while (Running)
    {
        if (ModalAdvance() == MODAL_CONFIRMED)
        {
            Result = 0;
            break;
        }

        if (NeedsRender || AnimationFrame)
        {
            INT32 Width;
            INT32 Height;

            if (NeedsRender)
            {
                SettingsWindowRender();
            }

            if (!(SDL_GetWindowFlags(Window) & SDL_WINDOW_MINIMIZED) && SDL_GetCurrentRenderOutputSize(Renderer, &Width, &Height) && Width > 0 && Height > 0)
            {
                LayoutResize((FLOAT32) Width, (FLOAT32) Height);
                LayoutRender(Renderer);
                ModalResize((FLOAT32) Width, (FLOAT32) Height);
                ModalRender(Renderer);
                SDL_RenderPresent(Renderer);
            }

            NeedsRender = FALSE;
            AnimationFrame = FALSE;
        }

        if (ModalIsAnimating())
        {
            if (!SDL_WaitEventTimeout(&Event, 8))
            {
                AnimationFrame = TRUE;
                continue;
            }

            AnimationFrame = TRUE;
        }
        else if (!SDL_WaitEvent(&Event))
        {
            SDL_Log("Could not wait for an event: %s", SDL_GetError());
            break;
        }

        do
        {
            if (ExplorerHandleDialog(&Event))
            {
                NeedsRender = TRUE;
                continue;
            }

            SDL_Window *EventWindow = SDL_GetWindowFromEvent(&Event);

            if (Event.type == SDL_EVENT_QUIT)
            {
                Running = FALSE;
                Result  = 0;
                break;
            }

            if (Event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && EventWindow == Window)
            {
                if (!ModalIsOpen() && !ModalOpen("종료 확인", "CStar를 종료하시겠어요?", "종료"))
                {
                    Running = FALSE;
                    Result  = 0;
                    break;
                }

                NeedsRender = TRUE;
                continue;
            }

            BOOLEAN HandledByModal = !ModalIsOpen() && SettingsWindowHandleEvent(&Event);

            if ((EventWindow == Window || (EventWindow && HandledByModal)) && CStarNeedsRender(&Event))
            {
                NeedsRender = TRUE;
            }

            if (HandledByModal || EventWindow != Window)
            {
                continue;
            }

            if (Event.type == SDL_EVENT_MOUSE_MOTION || Event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || Event.type == SDL_EVENT_MOUSE_BUTTON_UP || Event.type == SDL_EVENT_MOUSE_WHEEL)
            {
                if (!SDL_ConvertEventToRenderCoordinates(Renderer, &Event))
                {
                    continue;
                }
            }

            if (ModalIsOpen())
            {
                ModalHandleEvent(&Event);
                continue;
            }

            INT32 Width;
            INT32 Height;

            if (SDL_GetCurrentRenderOutputSize(Renderer, &Width, &Height))
            {
                LayoutResize((FLOAT32) Width, (FLOAT32) Height);
                LayoutHandleEvent(&Event);
            }
        }
        while (SDL_PollEvent(&Event));
    }

    ModalDestroy();
    LayoutDestroy();
    SDL_DestroyRenderer(Renderer);

CleanupWindow:
    SDL_DestroyWindow(Window);

CleanupSDL:
    SDL_Quit();

    return Result;
}