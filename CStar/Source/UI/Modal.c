// CStar/Source/UI/Modal.c
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#include <UI/Modal.h>
#include <UI/Components/Button.h>
#include <UI/Theme.h>

#define MODAL_ANIMATION_MS 65

STATIC TTF_Text *Labels[5];
STATIC SDL_Texture *AnimationFrame;
STATIC UINT64    AnimationEnd;
STATIC INT32     Choice;
STATIC SDL_FRect Panel;
STATIC SDL_FRect Buttons[3];
STATIC INT32     Pressed = -1;

STATIC VOID ModalReleaseAnimationFrame(VOID)
{
    SDL_DestroyTexture(AnimationFrame);
    AnimationFrame = NULLPTR;
}

VOID ModalDestroy(VOID)
{
    ModalReleaseAnimationFrame();
    for (INT32 Index = 0; Index < (INT32) SDL_arraysize(Labels); Index++)
    {
        TTF_DestroyText(Labels[Index]);
        Labels[Index] = NULLPTR;
    }

    Pressed = -1;
    AnimationEnd = 0;
    Choice = MODAL_PENDING;
}

BOOLEAN ModalOpen(CONST CHAR8 *Title, CONST CHAR8 *Message, CONST CHAR8 *Confirm)
{
    ModalDestroy();
    Labels[0] = FontCreateText(Title);
    Labels[1] = FontCreateText(Message);
    Labels[2] = FontCreateText(Confirm);
    Labels[3] = FontCreateText("취소");
    Labels[4] = FontCreateIconText(NULLPTR, "");

    if (!Labels[4])
    {
        Labels[4] = FontCreateText("×");
    }

    if (!Labels[0] || !Labels[1] || !Labels[2] || !Labels[3])
    {
        ModalDestroy();
        return FALSE;
    }

    AnimationEnd = SDL_GetTicks() + MODAL_ANIMATION_MS;
    return TRUE;
}

BOOLEAN ModalIsOpen(VOID)
{
    return Labels[0] != NULLPTR;
}

BOOLEAN ModalIsAnimating(VOID)
{
    return AnimationEnd != 0;
}

INT32 ModalAdvance(VOID)
{
    if (!AnimationEnd || SDL_GetTicks() < AnimationEnd)
    {
        return MODAL_PENDING;
    }

    AnimationEnd = 0;
    ModalReleaseAnimationFrame();
    INT32 Result = Choice;

    if (Result != MODAL_PENDING)
    {
        ModalDestroy();
    }

    return Result;
}

STATIC VOID ModalBeginClose(INT32 Result)
{
    Choice = Result;
    AnimationEnd = SDL_GetTicks() + MODAL_ANIMATION_MS;
    Pressed = -1;
}

VOID ModalResize(FLOAT32 Width, FLOAT32 Height)
{
    FLOAT32 PanelWidth = SDL_clamp(Width - 32.0f, 0.0f, 456.0f);

    if (Panel.w != PanelWidth)
    {
        ModalReleaseAnimationFrame();
    }

    Panel      = (SDL_FRect) {SDL_roundf((Width - PanelWidth) * 0.5f), SDL_roundf((Height - 172.0f) * 0.5f), PanelWidth, 172.0f};
    Buttons[0] = (SDL_FRect) {Panel.x + Panel.w - 224.0f, Panel.y + 115.0f, 96.0f, 36.0f};
    Buttons[1] = (SDL_FRect) {Panel.x + Panel.w - 112.0f, Buttons[0].y, 96.0f, 36.0f};
    Buttons[2] = (SDL_FRect) {Panel.x + Panel.w - 38.0f, Panel.y + 8.0f, 28.0f, 28.0f};
}

VOID ModalHandleEvent(CONST SDL_Event *Event)
{
    if (ModalIsAnimating())
    {
        return;
    }

    if (Event->type == SDL_EVENT_KEY_DOWN && Event->key.key == SDLK_ESCAPE)
    {
        ModalBeginClose(MODAL_CANCELLED);
        return;
    }

    if (Event->type == SDL_EVENT_WINDOW_FOCUS_LOST)
    {
        Pressed = -1;
    }

    if ((Event->type == SDL_EVENT_MOUSE_BUTTON_DOWN || Event->type == SDL_EVENT_MOUSE_BUTTON_UP) && Event->button.button == SDL_BUTTON_LEFT)
    {
        SDL_FPoint Point = {Event->button.x, Event->button.y};
        INT32 Hit = -1;

        for (INT32 Index = 0; Index < (INT32) SDL_arraysize(Buttons); Index++)
        {
            if (SDL_PointInRectFloat(&Point, &Buttons[Index]))
            {
                Hit = Index;
                break;
            }
        }

        if (Event->type == SDL_EVENT_MOUSE_BUTTON_DOWN)
        {
            Pressed = Hit;
        }
        else
        {
            INT32 Previous = Pressed;
            Pressed = -1;

            if (Hit >= 0 && Hit == Previous)
            {
                ModalBeginClose(Hit == 0 ? MODAL_CONFIRMED : MODAL_CANCELLED);
            }
        }
    }

}

STATIC VOID ModalDrawContents(SDL_Renderer *Renderer, FLOAT32 OffsetX, FLOAT32 OffsetY)
{
    SDL_FRect Bounds = {Panel.x + OffsetX, Panel.y + OffsetY, Panel.w, Panel.h};
    SDL_BlendMode Previous = SDL_BLENDMODE_NONE;
    SDL_FRect Inner  = {Bounds.x + 1.0f, Bounds.y + 1.0f, Bounds.w - 2.0f, Bounds.h - 2.0f};

    SDL_GetRenderDrawBlendMode(Renderer, &Previous);
    SDL_SetRenderDrawBlendMode(Renderer, SDL_BLENDMODE_BLEND);
    for (INT32 Spread = 4; Spread > 0; Spread--)
    {
        FLOAT32 Margin  = (FLOAT32) Spread;
        SDL_FRect Shadow = {Bounds.x - Margin, Bounds.y - Margin, Bounds.w + 2.0f * Margin, Bounds.h + 2.0f * Margin};

        SDL_SetRenderDrawColor(Renderer, 0, 0, 0, 20);
        ButtonFillRounded(Renderer, &Shadow, 10.0f + Margin);
    }

    SDL_SetRenderDrawBlendMode(Renderer, Previous);

    SDL_SetRenderDrawColor(Renderer, THEME_BORDER);
    ButtonFillRounded(Renderer, &Bounds, 10.0f);
    SDL_SetRenderDrawColor(Renderer, THEME_CHROME);
    ButtonFillRounded(Renderer, &Inner, 9.0f);
    FontDraw(Labels[0], Bounds.x + 24.0f, Bounds.y + 20.0f);
    FontDraw(Labels[1], Bounds.x + 24.0f, Bounds.y + 58.0f);

    for (INT32 Index = 0; Index < (INT32) SDL_arraysize(Buttons); Index++)
    {
        SDL_FRect Rect = Buttons[Index];
        Rect.x += OffsetX;
        Rect.y += OffsetY;
        BOOLEAN Held;
        BOOLEAN Hovered = !ModalIsAnimating() && ButtonIsHovered(Renderer, &Rect, &Held);
        INT32 Width;

        if (Index < 2 || Hovered)
        {
            ButtonDrawSurface(Renderer, &Rect, Index == 0, TRUE, Hovered, Hovered && Pressed == Index);
        }

        if (Labels[Index + 2] && TTF_GetTextSize(Labels[Index + 2], &Width, NULLPTR))
        {
            ButtonDrawLabel(Labels[Index + 2], Rect.x + (Rect.w - (FLOAT32) Width) * 0.5f, &Rect);
        }
    }
}

VOID ModalRender(SDL_Renderer *Renderer)
{
    if (!ModalIsOpen())
    {
        return;
    }

    if (!ModalIsAnimating())
    {
        ModalDrawContents(Renderer, 0.0f, 0.0f);
        return;
    }

    UINT64 Now = SDL_GetTicks();
    FLOAT32 Remaining = AnimationEnd > Now ? (FLOAT32) (AnimationEnd - Now) / MODAL_ANIMATION_MS : 0.0f;
    FLOAT32 Progress = 1.0f - Remaining;
    FLOAT32 Visible = Choice == MODAL_PENDING ? 1.0f - Remaining * Remaining * Remaining : 1.0f - Progress * Progress;
    FLOAT32 Height = (Panel.h + 8.0f) * Visible;

    if (Height < 1.0f)
    {
        return;
    }

    if (!AnimationFrame)
    {
        AnimationFrame = SDL_CreateTexture(Renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, (INT32) Panel.w + 8, (INT32) Panel.h + 8);

        if (!AnimationFrame || !SDL_SetRenderTarget(Renderer, AnimationFrame))
        {
            ModalReleaseAnimationFrame();
            ModalDrawContents(Renderer, 0.0f, 0.0f);
            return;
        }

        SDL_SetRenderDrawColor(Renderer, 0, 0, 0, 0);
        SDL_RenderClear(Renderer);
        ModalDrawContents(Renderer, 4.0f - Panel.x, 4.0f - Panel.y);
        SDL_SetRenderTarget(Renderer, NULLPTR);
        SDL_SetTextureScaleMode(AnimationFrame, SDL_SCALEMODE_LINEAR);
        SDL_SetTextureBlendMode(AnimationFrame, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
    }

    SDL_FRect Destination = {Panel.x - 4.0f, Panel.y + (Panel.h - Height) * 0.5f, Panel.w + 8.0f, Height};

    SDL_RenderTexture(Renderer, AnimationFrame, NULLPTR, &Destination);
}
