// CStar/Source/UI/Modal.c
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#include <UI/Modal.h>
#include <UI/Layout.h>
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

STATIC SDL_Window     *ModalWindow;
STATIC SDL_Renderer   *ModalRenderer;
STATIC TTF_TextEngine *ModalEngine;
STATIC SDL_FRect Panel;
STATIC SDL_FRect Tabs[2];
STATIC SDL_FRect Actions[MODAL_ACTION_COUNT];
STATIC SDL_FRect FontTrack;
STATIC SCROLLBAR_DRAG ScrollDrag;
STATIC TTF_Text *Title;
STATIC TTF_Text *TabLabels[2];
STATIC TTF_Text *PageDetails[2];
STATIC TTF_Text *ActionLabels[MODAL_ACTION_COUNT];
STATIC TTF_Text *PreviewText;
STATIC TTF_Text *PreviewToggle;
STATIC TTF_Text *PreviewCheckMark;
STATIC SDL_FRect FontButton;
STATIC FONT_CATALOG Fonts;
STATIC TTF_Text    *FontRows[MODAL_FONT_ROWS];
STATIC SDL_FRect    FontPopup;
STATIC FLOAT32      FontFirst;
STATIC INT32        SelectedFont;
STATIC INT32        SavedFontIndex;
STATIC TTF_Font    *SavedFont;
STATIC BOOLEAN      FontMenuOpen;
STATIC SDL_FRect PreviewCheck;
STATIC SDL_FRect PreviewInput;
STATIC SDL_FRect PreviewTrack;
STATIC CHAR8     PreviewBuffer[64] = "CStar";
STATIC FLOAT32   PreviewOffset;
STATIC BOOLEAN   PreviewVisible = TRUE;
STATIC BOOLEAN   PreviewFocused;
STATIC INT32     Page;
STATIC BOOLEAN   Open;

STATIC VOID ModalFill(SDL_Renderer *Renderer, CONST SDL_FRect *Rect, SDL_Color Color)
{
    SDL_SetRenderDrawColor(Renderer, Color.r, Color.g, Color.b, Color.a);
    SDL_RenderFillRect(Renderer, Rect);
}

STATIC VOID ModalUpdateFontRows(VOID)
{
    for (INT32 Row = 0; Row < MODAL_FONT_ROWS; Row++)
    {
        INT32 Index = (INT32) FontFirst + Row;

        if (FontRows[Row] && Index < Fonts.Count)
        {
            TTF_SetTextString(FontRows[Row], Fonts.Entries[Index].Name, 0);
        }
    }
}

STATIC VOID ModalSetFont(TTF_Font *Font)
{
    TTF_Text *Labels[] = {Title, TabLabels[0], TabLabels[1], PageDetails[0], PageDetails[1], ActionLabels[0], ActionLabels[1], ActionLabels[2], PreviewText, PreviewToggle};

    LayoutSetFont(Font);

    for (INT32 Index = 0; Index < (INT32) SDL_arraysize(Labels); Index++)
    {
        if (Labels[Index])
        {
            TTF_SetTextFont(Labels[Index], Font);
        }
    }

    for (INT32 Row = 0; Row < MODAL_FONT_ROWS; Row++)
    {
        if (FontRows[Row])
        {
            TTF_SetTextFont(FontRows[Row], Font);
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
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Font could not be opened", SDL_GetError(), ModalWindow);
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

STATIC BOOLEAN ModalApplyFont(VOID)
{
    if (SelectedFont == SavedFontIndex)
    {
        return TRUE;
    }

    CONST FONT_ENTRY *Entry = &Fonts.Entries[SelectedFont];

    if (!SettingsSaveFont(Entry->Path, Entry->Face))
    {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Font could not be saved", "Check that Settings.json is valid JSON and its folder is writable.", ModalWindow);
        return FALSE;
    }

    TTF_CloseFont(SavedFont);
    SavedFont      = NULLPTR;
    SavedFontIndex = SelectedFont;
    return TRUE;
}

STATIC VOID ModalCreateLabels(VOID)
{
    Title          = FontCreateTextForEngine(ModalEngine, "CStar Settings");
    TabLabels[0]   = FontCreateTextForEngine(ModalEngine, "Appearance");
    TabLabels[1]   = FontCreateTextForEngine(ModalEngine, "Window");
    CSTAR_SETTINGS Settings = SettingsLoad();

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

    PageDetails[0] = FontCreateTextForEngine(ModalEngine, Fonts.Count ? Fonts.Entries[SelectedFont].Name : "No fonts found");
    PageDetails[1] = FontCreateTextForEngine(ModalEngine, "SDL3 / OpenGL");

    for (INT32 Row = 0; Row < MODAL_FONT_ROWS; Row++)
    {
        FontRows[Row] = FontCreateTextForEngine(ModalEngine, " ");
    }
    SavedFontIndex                    = SelectedFont;
    ActionLabels[MODAL_ACTION_OK]     = FontCreateTextForEngine(ModalEngine, "확인");
    ActionLabels[MODAL_ACTION_CANCEL] = FontCreateTextForEngine(ModalEngine, "취소");
    ActionLabels[MODAL_ACTION_APPLY]  = FontCreateTextForEngine(ModalEngine, "적용");
    PreviewText    = FontCreateTextForEngine(ModalEngine, PreviewBuffer);
    PreviewToggle    = FontCreateTextForEngine(ModalEngine, "Show font preview");
    PreviewCheckMark = FontCreateCheckboxMark(ModalEngine);
}

VOID ModalOpen(VOID)
{
    if (ModalWindow)
    {
        Open = SDL_ShowWindow(ModalWindow);
        return;
    }

    ModalWindow = SDL_CreateWindow("CStar Settings", 920, 620, SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);

    if (!ModalWindow)
    {
        SDL_Log("Could not create Settings window: %s", SDL_GetError());
        return;
    }

    SDL_SetWindowMinimumSize(ModalWindow, 640, 360);

    ModalRenderer = SDL_CreateRenderer(ModalWindow, "opengl");

    if (!ModalRenderer)
    {
        SDL_Log("Could not create Settings renderer: %s", SDL_GetError());
        ModalDestroy();
        return;
    }

    ModalEngine = TTF_CreateRendererTextEngine(ModalRenderer);
    ModalCreateLabels();
    Open = SDL_ShowWindow(ModalWindow);
}

STATIC VOID ModalSetPreviewFocus(BOOLEAN Focused)
{
    if (Focused != PreviewFocused)
    {
        PreviewFocused = Focused ? SDL_StartTextInput(ModalWindow) : FALSE;

        if (!Focused)
        {
            SDL_StopTextInput(ModalWindow);
        }
    }
}

STATIC VOID ModalClose(VOID)
{
    ModalSetPreviewFocus(FALSE);
    FontMenuOpen = FALSE;
    ScrollDrag.Dragging = FALSE;
    SDL_HideWindow(ModalWindow);
    Open = FALSE;
}

STATIC VOID ModalResize(FLOAT32 Width, FLOAT32 Height)
{
    Panel   = (SDL_FRect) {0.0f, 0.0f, Width, Height};
    Tabs[0] = (SDL_FRect) {Panel.x + 12.0f, Panel.y + 60.0f, 168.0f, 40.0f};
    Tabs[1] = (SDL_FRect) {Tabs[0].x, Tabs[0].y + 46.0f, Tabs[0].w, Tabs[0].h};
    FontButton    = (SDL_FRect) {216.0f, 102.0f, Width - 250.0f, 38.0f};
    FontPopup     = (SDL_FRect) {FontButton.x, FontButton.y + FontButton.h + 4.0f, FontButton.w, SDL_min(Fonts.Count, MODAL_FONT_ROWS) * MODAL_FONT_ROW_SIZE + 8.0f};
    PreviewTrack  = (SDL_FRect) {Width - 18.0f, 146.0f, 8.0f, SDL_max(0.0f, Height - 218.0f)};
    PreviewOffset = ScrollbarClamp(PreviewOffset, PreviewTrack.h, MODAL_PREVIEW_HEIGHT);
    PreviewCheck  = (SDL_FRect) {216.0f, PreviewTrack.y + 12.0f - PreviewOffset, 22.0f, 22.0f};
    PreviewInput  = (SDL_FRect) {216.0f, PreviewTrack.y + 66.0f - PreviewOffset, Width - 250.0f, 38.0f};
    FontTrack = (SDL_FRect) {FontPopup.x + FontPopup.w - 16.0f, FontPopup.y + 4.0f, 12.0f, FontPopup.h - 8.0f};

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

    if (!SDL_ConvertEventToRenderCoordinates(ModalRenderer, &Converted))
    {
        return FALSE;
    }

    if (FontMenuOpen)
    {
        FLOAT32 Offset = FontFirst * MODAL_FONT_ROW_SIZE;

        if (ScrollbarDragEvent(&ScrollDrag, &Converted, &FontTrack, Fonts.Count * MODAL_FONT_ROW_SIZE, &Offset))
        {
            INT32 Previous = (INT32) FontFirst;

            FontFirst = Offset / MODAL_FONT_ROW_SIZE;

            if ((INT32) FontFirst != Previous)
            {
                ModalUpdateFontRows();
            }

            return TRUE;
        }

        return FALSE;
    }

    return ScrollbarDragEvent(&ScrollDrag, &Converted, &PreviewTrack, MODAL_PREVIEW_HEIGHT, &PreviewOffset);
}

BOOLEAN ModalHandleEvent(CONST SDL_Event *Event)
{
    if (!Open)
    {
        return FALSE;
    }

    if (SDL_GetWindowFromEvent(Event) != ModalWindow)
    {
        return TRUE;
    }

    if (ModalScrollPointer(Event))
    {
        return TRUE;
    }

    if (Event->type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
    {
        ModalRestoreFont();
        ModalClose();
    }
    else if (Event->type == SDL_EVENT_KEY_DOWN && Event->key.key == SDLK_ESCAPE)
    {
        if (FontMenuOpen)
        {
            FontMenuOpen = FALSE;
            ScrollDrag.Dragging = FALSE;
        }
        else
        {
            ModalRestoreFont();
            ModalClose();
        }
    }
    else if (Event->type == SDL_EVENT_WINDOW_FOCUS_LOST)
    {
        ScrollDrag.Dragging = FALSE;
        ModalSetPreviewFocus(FALSE);
    }
    else if (Page == 0 && PreviewFocused && TextInputEdit(PreviewBuffer, sizeof(PreviewBuffer), Event))
    {
        if (PreviewText)
        {
            TTF_SetTextString(PreviewText, PreviewBuffer, 0);
        }
    }
    else if (Page == 0 && Event->type == SDL_EVENT_MOUSE_WHEEL)
    {
        FLOAT32 Direction = Event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -1.0f : 1.0f;

        if (FontMenuOpen)
        {
            FontFirst = SDL_clamp(FontFirst - Event->wheel.y * Direction * 3.0f, 0.0f, (FLOAT32) SDL_max(0, Fonts.Count - MODAL_FONT_ROWS));
            ModalUpdateFontRows();
        }
        else
        {
            PreviewOffset = ScrollbarClamp(PreviewOffset - Event->wheel.y * Direction * 32.0f, PreviewTrack.h, MODAL_PREVIEW_HEIGHT);
        }
    }
    else if (Event->type == SDL_EVENT_MOUSE_BUTTON_UP && Event->button.button == SDL_BUTTON_LEFT)
    {
        SDL_Event Converted = *Event;

        if (!SDL_ConvertEventToRenderCoordinates(ModalRenderer, &Converted))
        {
            return TRUE;
        }

        SDL_FPoint Point = {Converted.button.x, Converted.button.y};

        BOOLEAN InPreview = Page == 0 && Point.y >= PreviewTrack.y && Point.y < PreviewTrack.y + PreviewTrack.h;

        ModalSetPreviewFocus(!FontMenuOpen && InPreview && PreviewVisible && SDL_PointInRectFloat(&Point, &PreviewInput));

        if (Page == 0 && SDL_PointInRectFloat(&Point, &FontButton))
        {
            ModalSetPreviewFocus(FALSE);
            FontMenuOpen = Fonts.Count > 0 && !FontMenuOpen;
            FontFirst    = (FLOAT32) SDL_min(SelectedFont, SDL_max(0, Fonts.Count - MODAL_FONT_ROWS));
            ModalUpdateFontRows();
        }
        else if (FontMenuOpen)
        {
            FontMenuOpen = FALSE;

            if (SDL_PointInRectFloat(&Point, &FontPopup) && Point.y >= FontPopup.y + 4.0f && Point.y < FontPopup.y + FontPopup.h - 4.0f)
            {
                INT32 Index = (INT32) FontFirst + (INT32) ((Point.y - FontPopup.y - 4.0f) / MODAL_FONT_ROW_SIZE);

                if (Index < Fonts.Count && Index != SelectedFont)
                {
                    ModalSelectFont(Index);
                }
            }
        }
        else if (InPreview && SDL_PointInRectFloat(&Point, &PreviewTrack))
        {
            PreviewOffset = ScrollbarPositionAt(&PreviewTrack, Point.y, MODAL_PREVIEW_HEIGHT);
        }
        else if (InPreview && CheckboxToggleAt(&PreviewCheck, &Point, &PreviewVisible))
        {
            return TRUE;
        }
        else if (SDL_PointInRectFloat(&Point, &Actions[MODAL_ACTION_OK]))
        {
            if (ModalApplyFont())
            {
                ModalClose();
            }
        }
        else if (SDL_PointInRectFloat(&Point, &Actions[MODAL_ACTION_CANCEL]))
        {
            ModalRestoreFont();
            ModalClose();
        }
        else if (SDL_PointInRectFloat(&Point, &Actions[MODAL_ACTION_APPLY]))
        {
            ModalApplyFont();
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
    SDL_FRect Active = {FontPopup.x + 4.0f, FontPopup.y + 4.0f + (SelectedFont - First) * MODAL_FONT_ROW_SIZE, FontPopup.w - 8.0f, MODAL_FONT_ROW_SIZE};

    DropdownDraw(Renderer, &FontPopup, &Active, SelectedFont >= First && SelectedFont < First + Count);

    SDL_Rect Clip = {(INT32) FontPopup.x + 8, (INT32) FontPopup.y + 4, (INT32) FontPopup.w - 24, (INT32) FontPopup.h - 8};

    SDL_SetRenderClipRect(Renderer, &Clip);

    for (INT32 Row = 0; Row < Count; Row++)
    {
        SDL_FRect Bounds = {FontPopup.x, FontPopup.y + 4.0f + Row * MODAL_FONT_ROW_SIZE, FontPopup.w, MODAL_FONT_ROW_SIZE};

        ButtonDrawLabel(FontRows[Row], Bounds.x + 12.0f, &Bounds);
    }

    SDL_SetRenderClipRect(Renderer, NULLPTR);

    ScrollbarDraw(Renderer, &FontTrack, FontFirst * MODAL_FONT_ROW_SIZE, Fonts.Count * MODAL_FONT_ROW_SIZE);
}

VOID ModalRender(VOID)
{
    INT32 Width;
    INT32 Height;

    if (!Open || !SDL_GetCurrentRenderOutputSize(ModalRenderer, &Width, &Height) || Width <= 0 || Height <= 0)
    {
        return;
    }

    ModalResize((FLOAT32) Width, (FLOAT32) Height);

    SDL_Renderer *Renderer = ModalRenderer;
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
        SDL_SetRenderDrawColor(Renderer, THEME_CHROME);
        ButtonFillRounded(Renderer, &FontButton, 6.0f);
        SDL_Rect FontClip = {(INT32) FontButton.x + 12, (INT32) FontButton.y, (INT32) FontButton.w - 44, (INT32) FontButton.h};

        SDL_SetRenderClipRect(Renderer, &FontClip);
        ButtonDrawLabel(PageDetails[0], FontButton.x + 12.0f, &FontButton);
        SDL_SetRenderClipRect(Renderer, NULLPTR);

        FLOAT32 ArrowX = FontButton.x + FontButton.w - 22.0f;
        FLOAT32 ArrowY = FontButton.y + FontButton.h * 0.5f;
        SDL_FPoint Arrow[] = {{ArrowX - 4.0f, ArrowY - 2.0f}, {ArrowX, ArrowY + 2.0f}, {ArrowX + 4.0f, ArrowY - 2.0f}};

        SDL_SetRenderDrawColor(Renderer, THEME_FOREGROUND);
        SDL_RenderLines(Renderer, Arrow, SDL_arraysize(Arrow));

        SDL_Rect Clip = {192, (INT32) PreviewTrack.y, Width - 192, (INT32) PreviewTrack.h};

        SDL_SetRenderClipRect(Renderer, &Clip);
        CheckboxDraw(Renderer, &PreviewCheck, PreviewVisible, PreviewCheckMark);
        ButtonDrawLabel(PreviewToggle, PreviewCheck.x + 32.0f, &PreviewCheck);

        if (PreviewVisible)
        {
            TextInputDraw(Renderer, &PreviewInput, PreviewFocused);

            SDL_Rect InputClip = {(INT32) PreviewInput.x + 8, (INT32) SDL_max(PreviewInput.y, PreviewTrack.y), (INT32) PreviewInput.w - 16, (INT32) SDL_max(0.0f, SDL_min(PreviewInput.y + PreviewInput.h, PreviewTrack.y + PreviewTrack.h) - SDL_max(PreviewInput.y, PreviewTrack.y))};

            if (InputClip.h > 0)
            {
                SDL_SetRenderClipRect(Renderer, &InputClip);
                ButtonDrawLabel(PreviewText, PreviewInput.x + 8.0f, &PreviewInput);
            }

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
        SDL_Color        Fill  = Index == MODAL_ACTION_OK ? (SDL_Color) {THEME_ACCENT} : (SDL_Color) {THEME_CHROME};
        INT32            Width;

        SDL_SetRenderDrawColor(Renderer, Fill.r, Fill.g, Fill.b, Fill.a);
        ButtonFillRounded(Renderer, Rect, 6.0f);

        if (Label && TTF_GetTextSize(Label, &Width, NULLPTR))
        {
            ButtonDrawLabel(Label, Rect->x + (Rect->w - (FLOAT32) Width) * 0.5f, Rect);
        }
    }
    ModalDrawFontMenu(Renderer);
    SDL_RenderPresent(Renderer);
}

VOID ModalDestroy(VOID)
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
    TTF_DestroyText(PreviewToggle);
    TTF_DestroyText(PreviewCheckMark);

    for (INT32 Row = 0; Row < MODAL_FONT_ROWS; Row++)
    {
        TTF_DestroyText(FontRows[Row]);
        FontRows[Row] = NULLPTR;
    }

    FontCatalogDestroy(&Fonts);

    if (ModalEngine)
    {
        TTF_DestroyRendererTextEngine(ModalEngine);
    }

    if (ModalRenderer)
    {
        SDL_DestroyRenderer(ModalRenderer);
    }

    if (ModalWindow)
    {
        SDL_DestroyWindow(ModalWindow);
    }

    ModalEngine   = NULLPTR;
    ModalRenderer = NULLPTR;
    ModalWindow   = NULLPTR;
}
