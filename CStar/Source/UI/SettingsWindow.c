// CStar/Source/UI/SettingsWindow.c
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#include <UI/SettingsWindow.h>
#include <UI/SubWindow.h>
#include <UI/Layout.h>
#include <UI/Explorer.h>
#include <Config/Settings.h>
#include <UI/Components/Button.h>
#include <UI/Components/Checkbox.h>
#include <UI/Components/Scrollbar.h>
#include <UI/Components/TextInput.h>
#include <UI/Theme.h>
#include <Graphics/Font.h>
#include <Graphics/FontCatalog.h>
#include <UI/Components/Dropdown.h>

#define MODAL_PREVIEW_HEIGHT 280.0f
#define MODAL_FONT_ROWS      5
#define MODAL_ACTION_OK      0
#define MODAL_ACTION_CANCEL  1
#define MODAL_ACTION_APPLY   2
#define MODAL_ACTION_COUNT   3
#define MODAL_FONT_ROW_SIZE  32.0f

STATIC SUB_WINDOW SubWindow;

STATIC SDL_FRect      Panel;
STATIC SDL_FRect      Tabs[2];
STATIC INT32          PressedAction = -1;
STATIC SDL_FRect      Actions[MODAL_ACTION_COUNT];
STATIC SDL_FRect      FontTrack;
STATIC SCROLLBAR_DRAG ScrollDrag;
STATIC TTF_Text      *Title;
STATIC TTF_Text      *TabLabels[2];
STATIC TTF_Text      *PageDetails[2];
STATIC TTF_Text      *ActionLabels[MODAL_ACTION_COUNT];
STATIC TTF_Text      *PreviewText;
STATIC TTF_Text      *PreviewComposition;
STATIC BOOLEAN        PreviewComposing;
STATIC TTF_Text      *PreviewToggle;
STATIC TTF_Text      *PreviewCheckMark;
STATIC SDL_FRect      SizeButtons[2];
STATIC TTF_Text      *SizeLabel;
STATIC TTF_Text      *SizeSigns[2];
STATIC INT32          IconSize;
STATIC INT32          SavedIconSize;
STATIC SDL_FRect      FontButton;
STATIC FONT_CATALOG   Fonts;
STATIC SDL_Texture   *FontRows[MODAL_FONT_ROWS];
STATIC INT32          RasterizedFontFirst = -1;
STATIC SDL_FRect      FontPopup;
STATIC FLOAT32        FontFirst;
STATIC INT32          SelectedFont;
STATIC INT32          SavedFontIndex;
STATIC TTF_Font      *SavedFont;
STATIC BOOLEAN        FontMenuOpen;
STATIC SDL_FRect      PreviewCheck;
STATIC SDL_FRect      PreviewInput;
STATIC SDL_FRect      PreviewTrack;
STATIC CHAR8          PreviewBuffer[64] = "CStar";
STATIC FLOAT32        PreviewOffset;
STATIC BOOLEAN        PreviewVisible = TRUE;
STATIC BOOLEAN        PreviewFocused;
STATIC INT32          Page;
STATIC BOOLEAN        Open;

STATIC VOID ModalFill(SDL_Renderer *Renderer, CONST SDL_FRect *Rect, SDL_Color Color)
{
    SDL_SetRenderDrawColor(Renderer, Color.r, Color.g, Color.b, Color.a);
    SDL_RenderFillRect(Renderer, Rect);
}

STATIC VOID ModalClearFontRows(VOID)
{
    for (INT32 Row = 0; Row < MODAL_FONT_ROWS; Row++)
    {
        SDL_DestroyTexture(FontRows[Row]);
        FontRows[Row] = NULLPTR;
    }

    RasterizedFontFirst = -1;
}

STATIC VOID ModalUpdateFontRows(INT32 First)
{
    if (RasterizedFontFirst == First)
    {
        return;
    }

    ModalClearFontRows();

    for (INT32 Row = 0; Row < MODAL_FONT_ROWS && First + Row < Fonts.Count; Row++)
    {
        CONST FONT_ENTRY *Entry   = &Fonts.Entries[First + Row];
        SDL_Surface      *Surface = FontRasterizeFace(Entry->Path, Entry->Face, Entry->Name);

        if (Surface)
        {
            FontRows[Row] = SDL_CreateTextureFromSurface(SubWindow.Renderer, Surface);
            SDL_DestroySurface(Surface);
        }
    }

    RasterizedFontFirst = First;
}

STATIC VOID ModalSetFont(TTF_Font *Font)
{
    TTF_Text *Labels[] = {Title, TabLabels[0], TabLabels[1], PageDetails[0], PageDetails[1], ActionLabels[0], ActionLabels[1], ActionLabels[2], PreviewText, PreviewToggle, PreviewComposition, SizeLabel, SizeSigns[0], SizeSigns[1]};

    LayoutSetFont(Font);

    for (INT32 Index = 0; Index < (INT32) SDL_arraysize(Labels); Index++)
    {
        if (Labels[Index])
        {
            TTF_SetTextFont(Labels[Index], Font);
        }
    }
}

STATIC VOID ModalUpdateSelectedFont(INT32 Index)
{
    SelectedFont = Index;

    if (PageDetails[0])
    {
        TTF_SetTextString(PageDetails[0], Fonts.Entries[Index].Name, 0);
    }
}

STATIC VOID ModalRestoreFont(VOID)
{
    if (!SavedFont)
    {
        return;
    }

    TTF_Font *Previous = FontSwapPrimary(SavedFont);

    ModalSetFont(SavedFont);
    ModalUpdateSelectedFont(SavedFontIndex);
    SavedFont = NULLPTR;
    TTF_CloseFont(Previous);
}

STATIC VOID ModalSelectFont(INT32 Index)
{
    if (Index == SavedFontIndex)
    {
        ModalRestoreFont();
        return;
    }

    CONST FONT_ENTRY *Entry = &Fonts.Entries[Index];
    TTF_Font         *Font  = FontOpenFace(Entry->Path, Entry->Face);

    if (!Font)
    {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Font could not be opened", SDL_GetError(), SubWindow.Window);
        return;
    }

    TTF_Font *Previous = FontSwapPrimary(Font);

    ModalSetFont(Font);
    ModalUpdateSelectedFont(Index);

    if (SavedFont)
    {
        TTF_CloseFont(Previous);
    }
    else
    {
        SavedFont = Previous;
    }
}

STATIC BOOLEAN ModalAppearanceChanged(VOID)
{
    return SelectedFont != SavedFontIndex || IconSize != SavedIconSize;
}

STATIC VOID ModalSetIconSize(INT32 Size)
{
    IconSize = SDL_clamp(Size, CSTAR_ICON_SIZE_MIN, CSTAR_ICON_SIZE_MAX);
    ExplorerSetIconSize(IconSize);

    if (SizeLabel)
    {
        CHAR8 Text[40];
        SDL_snprintf(Text, sizeof(Text), "Explorer icons: %d px", IconSize);
        TTF_SetTextString(SizeLabel, Text, 0);
    }
}

STATIC VOID ModalRevertAppearance(VOID)
{
    ModalRestoreFont();
    ModalSetIconSize(SavedIconSize);
}

STATIC BOOLEAN ModalApplyAppearance(VOID)
{
    if (!ModalAppearanceChanged())
    {
        return TRUE;
    }

    CONST FONT_ENTRY *Entry = SelectedFont != SavedFontIndex ? &Fonts.Entries[SelectedFont] : NULLPTR;

    if (!SettingsSaveAppearance(Entry ? Entry->Path : NULLPTR, Entry ? Entry->Face : 0, IconSize))
    {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Settings could not be saved", "Check that Settings.json is valid JSON and that its folder is writable.", SubWindow.Window);
        return FALSE;
    }

    TTF_CloseFont(SavedFont);
    SavedFont      = NULLPTR;
    SavedFontIndex = SelectedFont;
    SavedIconSize  = IconSize;
    return TRUE;
}

STATIC VOID ModalCreateLabels(VOID)
{
    Title                   = FontCreateTextForEngine(SubWindow.TextEngine, "CStar Settings");
    TabLabels[0]            = FontCreateTextForEngine(SubWindow.TextEngine, "Appearance");
    TabLabels[1]            = FontCreateTextForEngine(SubWindow.TextEngine, "Window");
    CSTAR_SETTINGS Settings = SettingsLoad();

    SizeLabel    = FontCreateTextForEngine(SubWindow.TextEngine, " ");
    SizeSigns[0] = FontCreateTextForEngine(SubWindow.TextEngine, "-");
    SizeSigns[1] = FontCreateTextForEngine(SubWindow.TextEngine, "+");
    SavedIconSize = Settings.IconSize;
    ModalSetIconSize(SavedIconSize);

    FontCatalogLoad(&Fonts);
    SelectedFont = Fonts.Count > Settings.Font ? Settings.Font : 0;

    for (INT32 Index = 0; *Settings.FontPath && Index < Fonts.Count; Index++)
    {
        if (Fonts.Entries[Index].Face == Settings.FontFace && !SDL_strcmp(Fonts.Entries[Index].Path, Settings.FontPath))
        {
            SelectedFont = Index;
            break;
        }
    }

    PageDetails[0] = FontCreateTextForEngine(SubWindow.TextEngine, Fonts.Count ? Fonts.Entries[SelectedFont].Name : "No fonts found");
    PageDetails[1] = FontCreateTextForEngine(SubWindow.TextEngine, "SDL3 / OpenGL");

    SavedFontIndex                    = SelectedFont;
    ActionLabels[MODAL_ACTION_OK]     = FontCreateTextForEngine(SubWindow.TextEngine, "확인");
    ActionLabels[MODAL_ACTION_CANCEL] = FontCreateTextForEngine(SubWindow.TextEngine, "취소");
    ActionLabels[MODAL_ACTION_APPLY]  = FontCreateTextForEngine(SubWindow.TextEngine, "적용");
    PreviewText                       = FontCreateTextForEngine(SubWindow.TextEngine, PreviewBuffer);
    PreviewComposition                = FontCreateTextForEngine(SubWindow.TextEngine, " ");
    PreviewToggle                     = FontCreateTextForEngine(SubWindow.TextEngine, "Show font preview");
    PreviewCheckMark                  = FontCreateIconText(SubWindow.TextEngine, "");
}

VOID SettingsWindowOpen(VOID)
{
    if (SubWindow.Window)
    {
        Open = SDL_ShowWindow(SubWindow.Window);
        return;
    }

    if (!SubWindowCreate(&SubWindow, "CStar Settings", 920, 620, 640, 360))
    {
        SDL_Log("Could not create Settings window: %s", SDL_GetError());
        return;
    }

    ModalCreateLabels();
    Open = SDL_ShowWindow(SubWindow.Window);
}

STATIC VOID ModalSetPreviewFocus(BOOLEAN Focused)
{
    if (Focused != PreviewFocused)
    {
        PreviewFocused = Focused ? SDL_StartTextInput(SubWindow.Window) : FALSE;

        if (!Focused)
        {
            SDL_StopTextInput(SubWindow.Window);
            PreviewComposing = FALSE;
        }
    }
}

STATIC VOID ModalClose(VOID)
{
    ModalSetPreviewFocus(FALSE);
    FontMenuOpen = FALSE;
    ModalClearFontRows();
    ScrollDrag.Dragging = FALSE;
    PressedAction       = -1;
    SDL_HideWindow(SubWindow.Window);
    Open = FALSE;
}

STATIC VOID ModalResize(FLOAT32 Width, FLOAT32 Height)
{
    Panel         = (SDL_FRect) {0.0f, 0.0f, Width, Height};
    Tabs[0]       = (SDL_FRect) {Panel.x + 12.0f, Panel.y + 60.0f, 168.0f, 40.0f};
    Tabs[1]       = (SDL_FRect) {Tabs[0].x, Tabs[0].y + 46.0f, Tabs[0].w, Tabs[0].h};
    FontButton    = (SDL_FRect) {216.0f, 102.0f, Width - 250.0f, 38.0f};
    FontPopup     = (SDL_FRect) {FontButton.x, FontButton.y + FontButton.h + 4.0f, FontButton.w, SDL_min(Fonts.Count, MODAL_FONT_ROWS) * MODAL_FONT_ROW_SIZE + 8.0f};
    SizeButtons[0] = (SDL_FRect) {Width - 106.0f, 147.0f, 34.0f, 34.0f};
    SizeButtons[1] = (SDL_FRect) {Width - 66.0f, 147.0f, 34.0f, 34.0f};
    PreviewTrack  = (SDL_FRect) {Width - 18.0f, 192.0f, 8.0f, SDL_max(0.0f, Height - 264.0f)};
    PreviewOffset = ScrollbarClamp(PreviewOffset, PreviewTrack.h, MODAL_PREVIEW_HEIGHT);
    PreviewCheck  = (SDL_FRect) {216.0f, PreviewTrack.y + 12.0f - PreviewOffset, 22.0f, 22.0f};
    PreviewInput  = (SDL_FRect) {216.0f, PreviewTrack.y + 66.0f - PreviewOffset, Width - 250.0f, 38.0f};
    FontTrack     = (SDL_FRect) {FontPopup.x + FontPopup.w - 16.0f, FontPopup.y + 4.0f, 12.0f, FontPopup.h - 8.0f};

    for (INT32 Index = 0; Index < MODAL_ACTION_COUNT; Index++)
    {
        Actions[Index] = (SDL_FRect) {Width - 338.0f + Index * 108.0f, Height - 50.0f, 96.0f, 36.0f};
    }
}

STATIC BOOLEAN ModalScrollPointer(CONST SDL_Event *Event)
{
    if (Page != 0 || (Event->type != SDL_EVENT_MOUSE_BUTTON_DOWN && Event->type != SDL_EVENT_MOUSE_BUTTON_UP && Event->type != SDL_EVENT_MOUSE_MOTION))
    {
        return FALSE;
    }

    SDL_Event Converted = *Event;

    if (!SDL_ConvertEventToRenderCoordinates(SubWindow.Renderer, &Converted))
    {
        return FALSE;
    }

    if (FontMenuOpen)
    {
        FLOAT32 Offset = FontFirst * MODAL_FONT_ROW_SIZE;

        if (ScrollbarDragEvent(&ScrollDrag, &Converted, &FontTrack, Fonts.Count * MODAL_FONT_ROW_SIZE, &Offset))
        {
            FontFirst = Offset / MODAL_FONT_ROW_SIZE;

            return TRUE;
        }

        return FALSE;
    }

    return ScrollbarDragEvent(&ScrollDrag, &Converted, &PreviewTrack, MODAL_PREVIEW_HEIGHT, &PreviewOffset);
}

BOOLEAN SettingsWindowHandleEvent(CONST SDL_Event *Event)
{
    if (!Open)
    {
        return FALSE;
    }

    if (SDL_GetWindowFromEvent(Event) != SubWindow.Window)
    {
        return TRUE;
    }

    if (ModalScrollPointer(Event))
    {
        return TRUE;
    }

    if (Event->type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
    {
        ModalRevertAppearance();
        ModalClose();
    }
    else if (Event->type == SDL_EVENT_KEY_DOWN && Event->key.key == SDLK_ESCAPE)
    {
        if (PreviewFocused && PreviewComposing)
        {
            SDL_ClearComposition(SubWindow.Window);
            PreviewComposing = FALSE;
        }
        else if (FontMenuOpen)
        {
            FontMenuOpen = FALSE;
            ModalClearFontRows();
            ScrollDrag.Dragging = FALSE;
        }
        else
        {
            ModalRevertAppearance();
            ModalClose();
        }
    }
    else if (Event->type == SDL_EVENT_WINDOW_FOCUS_LOST)
    {
        ScrollDrag.Dragging = FALSE;
        PressedAction       = -1;
        ModalSetPreviewFocus(FALSE);
    }
    else if (Page == 0 && PreviewFocused && Event->type == SDL_EVENT_TEXT_EDITING)
    {
        CONST CHAR8 *Text = Event->edit.text;

        PreviewComposing = Text && *Text && PreviewComposition && TTF_SetTextString(PreviewComposition, Text, 0);
    }
    else if (Page == 0 && PreviewFocused && (Event->type == SDL_EVENT_TEXT_INPUT || (!PreviewComposing && Event->type == SDL_EVENT_KEY_DOWN)))
    {
        if (Event->type == SDL_EVENT_TEXT_INPUT)
        {
            PreviewComposing = FALSE;
        }

        if (TextInputEdit(PreviewBuffer, sizeof(PreviewBuffer), Event) && PreviewText)
        {
            TTF_SetTextString(PreviewText, PreviewBuffer, 0);
        }

        if (Event->type == SDL_EVENT_TEXT_INPUT || Event->type == SDL_EVENT_KEY_DOWN)
        {
            return TRUE;
        }
    }
    else if (Page == 0 && Event->type == SDL_EVENT_MOUSE_WHEEL)
    {
        FLOAT32 Direction = Event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -1.0f : 1.0f;

        if (FontMenuOpen)
        {
            FontFirst = SDL_clamp(FontFirst - Event->wheel.y * Direction * 3.0f, 0.0f, (FLOAT32) SDL_max(0, Fonts.Count - MODAL_FONT_ROWS));
        }
        else
        {
            PreviewOffset = ScrollbarClamp(PreviewOffset - Event->wheel.y * Direction * 32.0f, PreviewTrack.h, MODAL_PREVIEW_HEIGHT);
        }
    }
    else if (Event->type == SDL_EVENT_MOUSE_BUTTON_DOWN && Event->button.button == SDL_BUTTON_LEFT)
    {
        SDL_Event Converted = *Event;
        PressedAction       = -1;

        if (!FontMenuOpen && SDL_ConvertEventToRenderCoordinates(SubWindow.Renderer, &Converted))
        {
            SDL_FPoint Point = {Converted.button.x, Converted.button.y};

            for (INT32 Index = 0; Index < MODAL_ACTION_COUNT; Index++)
            {
                if (SDL_PointInRectFloat(&Point, &Actions[Index]) && (Index != MODAL_ACTION_APPLY || ModalAppearanceChanged()))
                {
                    PressedAction = Index;
                    break;
                }
            }
        }
    }
    else if (Event->type == SDL_EVENT_MOUSE_BUTTON_UP && Event->button.button == SDL_BUTTON_LEFT)
    {
        SDL_Event Converted = *Event;

        if (!SDL_ConvertEventToRenderCoordinates(SubWindow.Renderer, &Converted))
        {
            return TRUE;
        }

        SDL_FPoint Point  = {Converted.button.x, Converted.button.y};
        INT32      Action = PressedAction;
        PressedAction     = -1;

        BOOLEAN InPreview = Page == 0 && Point.y >= PreviewTrack.y && Point.y < PreviewTrack.y + PreviewTrack.h;

        ModalSetPreviewFocus(!FontMenuOpen && InPreview && PreviewVisible && SDL_PointInRectFloat(&Point, &PreviewInput));

        if (Page == 0 && SDL_PointInRectFloat(&Point, &FontButton))
        {
            ModalSetPreviewFocus(FALSE);
            FontMenuOpen = Fonts.Count > 0 && !FontMenuOpen;

            if (!FontMenuOpen)
            {
                ModalClearFontRows();
            }
            FontFirst = (FLOAT32) SDL_min(SelectedFont, SDL_max(0, Fonts.Count - MODAL_FONT_ROWS));
        }
        else if (FontMenuOpen)
        {
            FontMenuOpen = FALSE;
            ModalClearFontRows();

            if (SDL_PointInRectFloat(&Point, &FontPopup) && Point.y >= FontPopup.y + 4.0f && Point.y < FontPopup.y + FontPopup.h - 4.0f)
            {
                INT32 Index = (INT32) FontFirst + (INT32) ((Point.y - FontPopup.y - 4.0f) / MODAL_FONT_ROW_SIZE);

                if (Index < Fonts.Count && Index != SelectedFont)
                {
                    ModalSelectFont(Index);
                }
            }
        }
        else if (Page == 0 && SDL_PointInRectFloat(&Point, &SizeButtons[0]))
        {
            ModalSetIconSize(IconSize - 1);
        }
        else if (Page == 0 && SDL_PointInRectFloat(&Point, &SizeButtons[1]))
        {
            ModalSetIconSize(IconSize + 1);
        }
        else if (InPreview && SDL_PointInRectFloat(&Point, &PreviewTrack))
        {
            PreviewOffset = ScrollbarPositionAt(&PreviewTrack, Point.y, MODAL_PREVIEW_HEIGHT);
        }
        else if (InPreview && CheckboxToggleAt(&PreviewCheck, &Point, &PreviewVisible))
        {
            return TRUE;
        }
        else if (Action == MODAL_ACTION_OK && SDL_PointInRectFloat(&Point, &Actions[MODAL_ACTION_OK]))
        {
            if (ModalApplyAppearance())
            {
                ModalClose();
            }
        }
        else if (Action == MODAL_ACTION_CANCEL && SDL_PointInRectFloat(&Point, &Actions[MODAL_ACTION_CANCEL]))
        {
            ModalRevertAppearance();
            ModalClose();
        }
        else if (Action == MODAL_ACTION_APPLY && SDL_PointInRectFloat(&Point, &Actions[MODAL_ACTION_APPLY]))
        {
            ModalApplyAppearance();
        }
        else
        {
            for (INT32 Index = 0; Index < (INT32) SDL_arraysize(Tabs); Index++)
            {
                if (SDL_PointInRectFloat(&Point, &Tabs[Index]))
                {
                    Page = Index;
                }
            }
        }
    }

    return TRUE;
}

STATIC VOID ModalDrawFontMenu(SDL_Renderer *Renderer)
{
    if (!FontMenuOpen)
    {
        return;
    }

    INT32 First = (INT32) FontFirst;
    INT32 Count = SDL_min(MODAL_FONT_ROWS, Fonts.Count - First);

    ModalUpdateFontRows(First);
    SDL_FRect Active = {FontPopup.x + 4.0f, FontPopup.y + 4.0f + (SelectedFont - First) * MODAL_FONT_ROW_SIZE, FontPopup.w - 8.0f, MODAL_FONT_ROW_SIZE};

    DropdownDraw(Renderer, &FontPopup, &Active, SelectedFont >= First && SelectedFont < First + Count);

    SDL_Rect Clip = {(INT32) FontPopup.x + 8, (INT32) FontPopup.y + 4, (INT32) FontPopup.w - 24, (INT32) FontPopup.h - 8};

    SDL_SetRenderClipRect(Renderer, &Clip);

    for (INT32 Row = 0; Row < Count; Row++)
    {
        SDL_FRect Bounds = {FontPopup.x, FontPopup.y + 4.0f + Row * MODAL_FONT_ROW_SIZE, FontPopup.w, MODAL_FONT_ROW_SIZE};

        FLOAT32 Width;
        FLOAT32 Height;

        if (FontRows[Row] && SDL_GetTextureSize(FontRows[Row], &Width, &Height))
        {
            SDL_FRect Destination = {SDL_roundf(Bounds.x + 12.0f), SDL_roundf(Bounds.y + (Bounds.h - Height) * 0.5f), Width, Height};

            SDL_RenderTexture(Renderer, FontRows[Row], NULLPTR, &Destination);
        }
    }

    SDL_SetRenderClipRect(Renderer, NULLPTR);

    ScrollbarDraw(Renderer, &FontTrack, FontFirst * MODAL_FONT_ROW_SIZE, Fonts.Count * MODAL_FONT_ROW_SIZE);
}

STATIC VOID ModalDrawPreviewInput(SDL_Renderer *Renderer, CONST SDL_Rect *Clip)
{
    if (Clip->w <= 0 || Clip->h <= 0)
    {
        return;
    }

    INT32 Width             = 0;
    INT32 CompositionWidth  = 0;
    INT32 CompositionHeight = 0;

    if (PreviewText && *PreviewBuffer)
    {
        TTF_GetTextSize(PreviewText, &Width, NULLPTR);
    }

    BOOLEAN Composing = PreviewFocused && PreviewComposing && TTF_GetTextSize(PreviewComposition, &CompositionWidth, &CompositionHeight);
    FLOAT32 X         = PreviewInput.x + 8.0f - SDL_max(0.0f, (FLOAT32) (Width + CompositionWidth - Clip->w + 1));

    SDL_SetRenderClipRect(Renderer, Clip);
    ButtonDrawLabel(PreviewText, X, &PreviewInput);

    if (Composing)
    {
        FLOAT32 Start = SDL_roundf(X + (FLOAT32) Width);
        FLOAT32 LineY = SDL_roundf(PreviewInput.y + (PreviewInput.h + (FLOAT32) CompositionHeight) * 0.5f) - 1.0f;

        ButtonDrawLabel(PreviewComposition, Start, &PreviewInput);
        SDL_SetRenderDrawColor(Renderer, THEME_FOREGROUND);
        SDL_RenderLine(Renderer, Start, LineY, Start + (FLOAT32) CompositionWidth - 1.0f, LineY);
    }

    if (PreviewFocused)
    {
        FLOAT32 Left;
        FLOAT32 Top;
        FLOAT32 Right;
        FLOAT32 Bottom;
        FLOAT32 Caret = SDL_clamp(X + (FLOAT32) Width, (FLOAT32) Clip->x, (FLOAT32) (Clip->x + Clip->w - 1));

        if (SDL_RenderCoordinatesToWindow(Renderer, Caret, (FLOAT32) Clip->y, &Left, &Top) && SDL_RenderCoordinatesToWindow(Renderer, Caret + 1.0f, (FLOAT32) (Clip->y + Clip->h), &Right, &Bottom))
        {
            SDL_Rect Area = {(INT32) Left, (INT32) Top, SDL_max(1, (INT32) (Right - Left)), SDL_max(1, (INT32) (Bottom - Top))};
            SDL_Rect Previous;

            if (!SDL_GetTextInputArea(SubWindow.Window, &Previous, NULLPTR) || !SDL_RectsEqual(&Area, &Previous))
            {
                SDL_SetTextInputArea(SubWindow.Window, &Area, 0);
            }
        }
    }
}

VOID SettingsWindowRender(VOID)
{
    INT32 Width;
    INT32 Height;

    if (!Open || (SDL_GetWindowFlags(SubWindow.Window) & SDL_WINDOW_MINIMIZED) || !SDL_GetCurrentRenderOutputSize(SubWindow.Renderer, &Width, &Height) || Width <= 0 || Height <= 0)
    {
        return;
    }

    ModalResize((FLOAT32) Width, (FLOAT32) Height);

    SDL_Renderer *Renderer = SubWindow.Renderer;
    SDL_FRect     Header   = {Panel.x, Panel.y, Panel.w, 48.0f};
    SDL_FRect     Rail     = {Panel.x, Header.y + Header.h, 192.0f, SDL_max(0.0f, Panel.h - 112.0f)};
    SDL_FRect     Footer   = {Panel.x, Panel.y + Panel.h - 64.0f, Panel.w, 64.0f};

    ModalFill(Renderer, &Panel, (SDL_Color) {THEME_EDITOR});
    ModalFill(Renderer, &Header, (SDL_Color) {THEME_CHROME});
    ModalFill(Renderer, &Rail, (SDL_Color) {THEME_SIDEBAR});
    ModalFill(Renderer, &Footer, (SDL_Color) {THEME_SIDEBAR});
    SDL_SetRenderDrawColor(Renderer, THEME_SELECTION);
    ButtonFillRounded(Renderer, &Tabs[Page], 6.0f);

    FontDraw(Title, Header.x + 20.0f, Header.y + 11.0f);
    FontDraw(TabLabels[0], Tabs[0].x + 12.0f, Tabs[0].y + 8.0f);
    FontDraw(TabLabels[1], Tabs[1].x + 12.0f, Tabs[1].y + 8.0f);
    FontDraw(TabLabels[Page], Rail.x + Rail.w + 24.0f, Rail.y + 22.0f);
    if (Page != 0)
    {
        FontDraw(PageDetails[Page], Rail.x + Rail.w + 24.0f, Rail.y + 60.0f);
    }
    if (Page == 0)
    {
        BOOLEAN Held;
        BOOLEAN Hovered = ButtonIsHovered(Renderer, &FontButton, &Held);

        ButtonDrawSurface(Renderer, &FontButton, FALSE, Fonts.Count > 0, Hovered, FontMenuOpen || (Hovered && Held));
        SDL_Rect FontClip = {(INT32) FontButton.x + 12, (INT32) FontButton.y, (INT32) FontButton.w - 44, (INT32) FontButton.h};

        SDL_SetRenderClipRect(Renderer, &FontClip);
        ButtonDrawLabel(PageDetails[0], FontButton.x + 12.0f, &FontButton);
        SDL_SetRenderClipRect(Renderer, NULLPTR);

        FLOAT32    ArrowX  = FontButton.x + FontButton.w - 22.0f;
        FLOAT32    ArrowY  = FontButton.y + FontButton.h * 0.5f;
        SDL_FPoint Arrow[] = {{ArrowX - 4.0f, ArrowY - 2.0f}, {ArrowX, ArrowY + 2.0f}, {ArrowX + 4.0f, ArrowY - 2.0f}};

        SDL_SetRenderDrawColor(Renderer, THEME_FOREGROUND);
        SDL_RenderLines(Renderer, Arrow, SDL_arraysize(Arrow));

        ButtonDrawLabel(SizeLabel, FontButton.x, &SizeButtons[0]);

        for (INT32 Index = 0; Index < 2; Index++)
        {
            CONST SDL_FRect *Bounds = &SizeButtons[Index];
            BOOLEAN Eligible = Index == 0 ? IconSize > CSTAR_ICON_SIZE_MIN : IconSize < CSTAR_ICON_SIZE_MAX;
            BOOLEAN SizeHeld = FALSE;
            BOOLEAN SizeHovered = !FontMenuOpen && ButtonIsHovered(Renderer, Bounds, &SizeHeld);
            INT32 SignWidth;

            ButtonDrawSurface(Renderer, Bounds, FALSE, Eligible, SizeHovered, SizeHeld && SizeHovered);

            if (SizeSigns[Index] && TTF_GetTextSize(SizeSigns[Index], &SignWidth, NULLPTR))
            {
                ButtonDrawLabel(SizeSigns[Index], Bounds->x + (Bounds->w - (FLOAT32) SignWidth) * 0.5f, Bounds);
            }
        }

        SDL_Rect Clip = {192, (INT32) PreviewTrack.y, Width - 192, (INT32) PreviewTrack.h};

        SDL_SetRenderClipRect(Renderer, &Clip);
        CheckboxDraw(Renderer, &PreviewCheck, PreviewVisible, PreviewCheckMark);
        ButtonDrawLabel(PreviewToggle, PreviewCheck.x + 32.0f, &PreviewCheck);

        if (PreviewVisible)
        {
            TextInputDraw(Renderer, &PreviewInput, PreviewFocused);

            SDL_Rect InputClip = {(INT32) PreviewInput.x + 8, (INT32) SDL_max(PreviewInput.y, PreviewTrack.y), (INT32) PreviewInput.w - 16, (INT32) SDL_max(0.0f, SDL_min(PreviewInput.y + PreviewInput.h, PreviewTrack.y + PreviewTrack.h) - SDL_max(PreviewInput.y, PreviewTrack.y))};

            ModalDrawPreviewInput(Renderer, &InputClip);

            SDL_SetRenderClipRect(Renderer, &Clip);
            FontDraw(PreviewText, PreviewInput.x, PreviewTrack.y + 208.0f - PreviewOffset);
        }

        SDL_SetRenderClipRect(Renderer, NULLPTR);
        ScrollbarDraw(Renderer, &PreviewTrack, PreviewOffset, MODAL_PREVIEW_HEIGHT);
    }

    for (INT32 Index = 0; Index < MODAL_ACTION_COUNT; Index++)
    {
        CONST SDL_FRect *Rect  = &Actions[Index];
        TTF_Text        *Label = ActionLabels[Index];
        BOOLEAN          Held;
        BOOLEAN          Enabled = Index != MODAL_ACTION_APPLY || ModalAppearanceChanged();
        BOOLEAN          Hovered = !FontMenuOpen && ButtonIsHovered(Renderer, Rect, &Held);
        INT32            Width;

        ButtonDrawSurface(Renderer, Rect, Index == MODAL_ACTION_OK, Enabled, Hovered, Hovered && Index == PressedAction);

        if (Label)
        {
            UINT8 Gray = Enabled ? 212 : 133;
            TTF_SetTextColor(Label, Gray, Gray, Gray, 255);
        }

        if (Label && TTF_GetTextSize(Label, &Width, NULLPTR))
        {
            ButtonDrawLabel(Label, Rect->x + (Rect->w - (FLOAT32) Width) * 0.5f, Rect);
        }
    }
    ModalDrawFontMenu(Renderer);
    SDL_RenderPresent(Renderer);
}

VOID SettingsWindowDestroy(VOID)
{
    TTF_DestroyText(Title);
    TTF_DestroyText(TabLabels[0]);
    TTF_DestroyText(TabLabels[1]);
    TTF_DestroyText(PageDetails[0]);
    TTF_DestroyText(PageDetails[1]);
    for (INT32 Index = 0; Index < MODAL_ACTION_COUNT; Index++)
    {
        TTF_DestroyText(ActionLabels[Index]);
    }

    TTF_CloseFont(SavedFont);
    SavedFont = NULLPTR;
    TTF_DestroyText(PreviewText);
    TTF_DestroyText(PreviewComposition);
    TTF_DestroyText(PreviewToggle);
    TTF_DestroyText(SizeLabel);
    TTF_DestroyText(SizeSigns[0]);
    TTF_DestroyText(SizeSigns[1]);
    TTF_DestroyText(PreviewCheckMark);

    ModalClearFontRows();

    FontCatalogDestroy(&Fonts);

    SubWindowDestroy(&SubWindow);
}
