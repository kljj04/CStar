// CStar/Source/UI/Components/TextInput.c
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#include <UI/Components/TextInput.h>
#include <UI/Theme.h>

BOOLEAN TextInputEdit(CHAR8 *Buffer, USIZE Capacity, CONST SDL_Event *Event)
{
    USIZE Length = SDL_strnlen(Buffer, Capacity);

    if (Length >= Capacity)
    {
        return FALSE;
    }

    if (Event->type == SDL_EVENT_TEXT_INPUT && Event->text.text && *Event->text.text)
    {
        USIZE Added = SDL_strlen(Event->text.text);

        if (Added < Capacity - Length)
        {
            SDL_memcpy(Buffer + Length, Event->text.text, Added + 1);
            return TRUE;
        }
    }
    else if (Event->type == SDL_EVENT_KEY_DOWN && Event->key.key == SDLK_BACKSPACE && Length > 0)
    {
        do
        {
            Length--;
        }
        while (Length > 0 && ((UINT8) Buffer[Length] & 0xC0) == 0x80);

        Buffer[Length] = 0;
        return TRUE;
    }

    return FALSE;
}

VOID TextInputDraw(SDL_Renderer *Renderer, CONST SDL_FRect *Bounds, BOOLEAN Focused)
{
    SDL_SetRenderDrawColor(Renderer, THEME_CHROME);
    SDL_RenderFillRect(Renderer, Bounds);

    if (Focused)
    {
        SDL_SetRenderDrawColor(Renderer, THEME_ACCENT);
    }
    else
    {
        SDL_SetRenderDrawColor(Renderer, THEME_BORDER);
    }

    SDL_RenderRect(Renderer, Bounds);
}
