// CStar/Source/Graphics/Font.c
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#include <Graphics/Font.h>
#include <Config/Settings.h>
#include <UI/Theme.h>

#define FONT_UI_SIZE         20.0f
#define FONT_SMALL_ICON_SIZE 12.0f

STATIC TTF_Font       *PrimaryFont;
STATIC TTF_Font       *FallbackFont;
STATIC TTF_Font       *IconFont;
STATIC TTF_Font       *SmallIconFont;
STATIC TTF_TextEngine *TextEngine;
STATIC BOOLEAN         FontInitialized;

TTF_Font *FontOpenFace(CONST CHAR8 *Path, INT32 Face)
{
    SDL_PropertiesID Properties = SDL_CreateProperties();

    if (!Properties)
    {
        return NULLPTR;
    }

    TTF_Font *Font = NULLPTR;

    if (SDL_SetStringProperty(Properties, TTF_PROP_FONT_CREATE_FILENAME_STRING, Path) && SDL_SetNumberProperty(Properties, TTF_PROP_FONT_CREATE_FACE_NUMBER, Face) && SDL_SetFloatProperty(Properties, TTF_PROP_FONT_CREATE_SIZE_FLOAT, FONT_UI_SIZE))
    {
        Font = TTF_OpenFontWithProperties(Properties);
    }

    SDL_DestroyProperties(Properties);
    return Font;
}

SDL_Surface *FontRasterizeFace(CONST CHAR8 *Path, INT32 Face, CONST CHAR8 *Text)
{
    TTF_Font *Font = FontOpenFace(Path, Face);

    if (Font && FallbackFont)
    {
        TTF_AddFallbackFont(Font, FallbackFont);
    }

    TTF_Font    *RenderFont = Font ? Font : (PrimaryFont ? PrimaryFont : FallbackFont);
    SDL_Surface *Surface    = RenderFont ? TTF_RenderText_Blended(RenderFont, Text, 0, (SDL_Color) {THEME_FOREGROUND}) : NULLPTR;

    TTF_CloseFont(Font);
    return Surface;
}

VOID FontInit(SDL_Renderer *Renderer)
{
    FontInitialized = TTF_Init();

    if (!FontInitialized)
    {
        SDL_Log("Font initialization failed: %s", SDL_GetError());
        return;
    }

    CONST CHAR8 *CompactPath = "CStar/Assets/Fonts/JetBrainsPretendardMonoNF/JetBrains-PretendardMono_NerdFont_Compact_SemiBold.ttf";
    CONST CHAR8 *JetBrainsPath = "CStar/Assets/Fonts/JetBrainsMonoNF/JetBrainsMonoNerdFont-Regular.ttf";
    CSTAR_SETTINGS Settings = SettingsLoad();

    CONST CHAR8 *Path = *Settings.FontPath ? Settings.FontPath : (Settings.Font == CSTAR_FONT_JETBRAINS_MONO ? JetBrainsPath : CompactPath);

    PrimaryFont = FontOpenFace(Path, Settings.FontFace);

    if (!PrimaryFont && SDL_strcmp(Path, CompactPath))
    {
        SDL_Log("Could not open selected font: %s", SDL_GetError());
        PrimaryFont = FontOpenFace(CompactPath, 0);
    }
    IconFont = FontOpenFace(CompactPath, 0);
    SmallIconFont = TTF_OpenFont(CompactPath, FONT_SMALL_ICON_SIZE);

    FallbackFont = TTF_OpenFont("CStar/Assets/Fonts/Pretendard/Pretendard-Regular.otf", FONT_UI_SIZE);

    if (!PrimaryFont || !FallbackFont)
    {
        SDL_Log("Could not load CStar fonts: %s", SDL_GetError());
    }

    if (PrimaryFont && FallbackFont && !TTF_AddFallbackFont(PrimaryFont, FallbackFont))
    {
        SDL_Log("Could not register Pretendard: %s", SDL_GetError());
    }

    TextEngine = TTF_CreateRendererTextEngine(Renderer);

    if (!TextEngine)
    {
        SDL_Log("Could not create text renderer: %s", SDL_GetError());
    }
}

TTF_Text *FontCreateText(CONST CHAR8 *Text)
{
    return FontCreateTextForEngine(TextEngine, Text);
}

STATIC TTF_Text *FontCreateWithFace(TTF_TextEngine *Engine, TTF_Font *Font, CONST CHAR8 *Text)
{
    if (!Engine || !Font)
    {
        return NULLPTR;
    }

    TTF_Text *Label = TTF_CreateText(Engine, Font, Text, 0);

    if (Label)
    {
        TTF_SetTextColor(Label, THEME_FOREGROUND);
    }

    return Label;
}

TTF_Text *FontCreateTextForEngine(TTF_TextEngine *Engine, CONST CHAR8 *Text)
{
    return FontCreateWithFace(Engine, PrimaryFont ? PrimaryFont : FallbackFont, Text);
}

TTF_Text *FontCreateIconText(TTF_TextEngine *Engine, CONST CHAR8 *Text)
{
    return FontCreateWithFace(Engine ? Engine : TextEngine, IconFont, Text);
}

TTF_Text *FontCreateSmallIconText(CONST CHAR8 *Text)
{
    return FontCreateWithFace(TextEngine, SmallIconFont, Text);
}

TTF_Font *FontSwapPrimary(TTF_Font *Font)
{
    TTF_Font *Previous = PrimaryFont;

    PrimaryFont = Font;

    if (Font && FallbackFont)
    {
        TTF_ClearFallbackFonts(Font);
        TTF_AddFallbackFont(Font, FallbackFont);
    }

    return Previous;
}

VOID FontDraw(TTF_Text *Text, FLOAT32 X, FLOAT32 Y)
{
    if (Text)
    {
        TTF_DrawRendererText(Text, SDL_roundf(X), SDL_roundf(Y));
    }
}

VOID FontDestroy(VOID)
{
    if (TextEngine)
    {
        TTF_DestroyRendererTextEngine(TextEngine);
        TextEngine = NULLPTR;
    }

    TTF_CloseFont(PrimaryFont);
    TTF_CloseFont(FallbackFont);
    TTF_CloseFont(IconFont);
    TTF_CloseFont(SmallIconFont);
    SmallIconFont = NULLPTR;
    IconFont = NULLPTR;
    PrimaryFont  = NULLPTR;
    FallbackFont = NULLPTR;

    if (FontInitialized)
    {
        TTF_Quit();
        FontInitialized = FALSE;
    }
}