// CStar/Source/UI/Layout.c
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#include <Types.h>
#include <UI/Theme.h>
#include <UI/Layout.h>
#include <UI/Explorer.h>
#include <UI/Components/Button.h>
#include <UI/Components/Dropdown.h>
#include <UI/SettingsWindow.h>
#include <UI/Splitter.h>
#include <Graphics/Font.h>
#include <Graphics/Icon.h>

#define LAYOUT_MENU_HEIGHT       48.0f
#define LAYOUT_ACTIVITY_WIDTH    48.0f
#define LAYOUT_STATUS_HEIGHT     32.0f
#define LAYOUT_SIDEBAR_WIDTH     240.0f
#define LAYOUT_SIDEBAR_MIN_WIDTH 120.0f
#define LAYOUT_EDITOR_MIN_WIDTH  240.0f

STATIC FLOAT32     LayoutWidth;
STATIC FLOAT32     LayoutHeight;
STATIC SDL_FRect   MenuBar;
STATIC SDL_FRect   ActivityBar;
STATIC SDL_FRect   Sidebar;
STATIC SDL_FRect   Editor;
STATIC SDL_FRect   StatusBar;
STATIC SDL_FRect   SidebarBounds;
STATIC SPLITTER    SidebarSplitter;
STATIC SDL_Cursor *ResizeCursor;
STATIC TTF_Text   *MenuLabel;
STATIC TTF_Text   *SettingsLabel;
STATIC TTF_Text   *SettingsShortcut;
STATIC SDL_FRect   SettingsRow;
STATIC SDL_FRect   MoreButton;
STATIC SDL_FRect   MenuPopup;
STATIC BOOLEAN     MenuOpen;
STATIC BOOLEAN     MenuHovered;
STATIC TTF_Text   *StatusLabel;

STATIC VOID LayoutUpdate(VOID)
{
    FLOAT32 ContentHeight = SDL_max(0.0f, LayoutHeight - LAYOUT_MENU_HEIGHT - LAYOUT_STATUS_HEIGHT);
    FLOAT32 ContentWidth  = SDL_max(0.0f, LayoutWidth - LAYOUT_ACTIVITY_WIDTH);
    FLOAT32 EditorX       = LAYOUT_ACTIVITY_WIDTH + SidebarSplitter.Position;

    MenuBar       = (SDL_FRect) {0, 0, LayoutWidth, LAYOUT_MENU_HEIGHT};
    ActivityBar   = (SDL_FRect) {0, LAYOUT_MENU_HEIGHT, LAYOUT_ACTIVITY_WIDTH, ContentHeight};
    Sidebar       = (SDL_FRect) {LAYOUT_ACTIVITY_WIDTH, LAYOUT_MENU_HEIGHT, SidebarSplitter.Position, ContentHeight};
    Editor        = (SDL_FRect) {EditorX, LAYOUT_MENU_HEIGHT, SDL_max(0.0f, LayoutWidth - EditorX), ContentHeight};
    StatusBar     = (SDL_FRect) {0, LayoutHeight - LAYOUT_STATUS_HEIGHT, LayoutWidth, LAYOUT_STATUS_HEIGHT};
    SidebarBounds = (SDL_FRect) {LAYOUT_ACTIVITY_WIDTH, LAYOUT_MENU_HEIGHT, ContentWidth, ContentHeight};
}

STATIC VOID LayoutUpdateCursor(VOID)
{
    SDL_Cursor *Cursor = SDL_GetDefaultCursor();

    if (ResizeCursor && (SidebarSplitter.Hovered || SidebarSplitter.Dragging))
    {
        Cursor = ResizeCursor;
    }

    if (SDL_GetCursor() != Cursor)
    {
        SDL_SetCursor(Cursor);
    }
}

VOID LayoutInit(SDL_Renderer *Renderer)
{
    FontInit(Renderer);
    IconInit(Renderer);
    ExplorerInit();

    SettingsLabel = FontCreateText("Settings...");
    SettingsShortcut = FontCreateText("Ctrl+Alt+S");
    MenuLabel     = FontCreateText("CStar");
    StatusLabel  = FontCreateText("Ready");

    ResizeCursor = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_W_RESIZE);

    SplitterInit(&SidebarSplitter, LAYOUT_SIDEBAR_WIDTH, LAYOUT_SIDEBAR_MIN_WIDTH, 600.0f, TRUE);

    LayoutResize(1280.0f, 800.0f);
}

VOID LayoutResize(FLOAT32 Width, FLOAT32 Height)
{
    LayoutWidth  = Width;
    LayoutHeight = Height;
    MoreButton = (SDL_FRect) {Width - 48.0f, 4.0f, 40.0f, 40.0f};
    MenuPopup   = (SDL_FRect) {Width - 324.0f, 44.0f, 312.0f, 46.0f};
    SettingsRow = (SDL_FRect) {MenuPopup.x + 6.0f, MenuPopup.y + 6.0f, MenuPopup.w - 12.0f, 34.0f};

    SidebarSplitter.MaxPosition = SDL_max(0.0f, Width - LAYOUT_ACTIVITY_WIDTH - LAYOUT_EDITOR_MIN_WIDTH);
    SidebarSplitter.MinPosition = SDL_min(LAYOUT_SIDEBAR_MIN_WIDTH, SidebarSplitter.MaxPosition);
    SidebarSplitter.Position    = SDL_clamp(SidebarSplitter.Position, SidebarSplitter.MinPosition, SidebarSplitter.MaxPosition);

    LayoutUpdate();
}

BOOLEAN LayoutHandleEvent(CONST SDL_Event *Event)
{
    if (Event->type == SDL_EVENT_KEY_DOWN && !Event->key.repeat && Event->key.key == SDLK_S && (Event->key.mod & SDL_KMOD_CTRL) && (Event->key.mod & SDL_KMOD_ALT))
    {
        MenuOpen = FALSE;
        SplitterCancelDrag(&SidebarSplitter);
        LayoutUpdateCursor();
        SettingsWindowOpen();
        return TRUE;
    }

    if (MenuOpen && Event->type == SDL_EVENT_KEY_DOWN && Event->key.key == SDLK_ESCAPE)
    {
        MenuOpen = FALSE;
        return TRUE;
    }

    if (Event->type == SDL_EVENT_WINDOW_FOCUS_LOST)
    {
        MenuOpen = FALSE;
    }

    if (Event->type == SDL_EVENT_MOUSE_MOTION && MenuOpen)
    {
        SDL_FPoint Point = {Event->motion.x, Event->motion.y};

        MenuHovered = SDL_PointInRectFloat(&Point, &SettingsRow);
        return TRUE;
    }

    if (Event->type == SDL_EVENT_MOUSE_BUTTON_DOWN && Event->button.button == SDL_BUTTON_LEFT && !SidebarSplitter.Dragging)
    {
        SDL_FPoint Point = {Event->button.x, Event->button.y};

        if (SDL_PointInRectFloat(&Point, &MoreButton))
        {
            MenuOpen = !MenuOpen;
            MenuHovered = FALSE;
            SidebarSplitter.Hovered = FALSE;
            LayoutUpdateCursor();
            return TRUE;
        }

        if (MenuOpen)
        {
            MenuOpen = FALSE;

            if (SDL_PointInRectFloat(&Point, &SettingsRow))
            {
                SettingsWindowOpen();
            }

            return TRUE;
        }
    }

    BOOLEAN Handled = SplitterHandleEvent(&SidebarSplitter, Event, &SidebarBounds);

    if (Handled)
    {
        LayoutUpdate();
    }

    LayoutUpdateCursor();

    return Handled || ExplorerHandleEvent(SDL_GetWindowFromEvent(Event), Event, &Sidebar, &Editor);
}

STATIC VOID LayoutRenderMenu(SDL_Renderer *Renderer)
{
    BOOLEAN Held;
    BOOLEAN Hovered = ButtonIsHovered(Renderer, &MoreButton, &Held);

    if (Hovered || MenuOpen)
    {
        ButtonDrawSurface(Renderer, &MoreButton, FALSE, TRUE, Hovered, MenuOpen || (Hovered && Held));
    }

    IconDrawMore(Renderer, MoreButton.x + 10.0f, MoreButton.y + 10.0f);

    if (!MenuOpen)
    {
        return;
    }

    DropdownDraw(Renderer, &MenuPopup, &SettingsRow, MenuHovered);
    IconDrawSettings(Renderer, SettingsRow.x + 10.0f, SettingsRow.y + 7.0f);
    ButtonDrawLabel(SettingsLabel, SettingsRow.x + 38.0f, &SettingsRow);

    INT32 ShortcutWidth;

    if (SettingsShortcut && TTF_GetTextSize(SettingsShortcut, &ShortcutWidth, NULLPTR))
    {
        ButtonDrawLabel(SettingsShortcut, SettingsRow.x + SettingsRow.w - 10.0f - (FLOAT32) ShortcutWidth, &SettingsRow);
    }
}

VOID LayoutRender(SDL_Renderer *Renderer)
{
    SDL_SetRenderDrawColor(Renderer, THEME_EDITOR);
    SDL_RenderClear(Renderer);

    SDL_SetRenderDrawColor(Renderer, THEME_EDITOR);
    SDL_RenderFillRect(Renderer, &Editor);

    SDL_SetRenderDrawColor(Renderer, THEME_SIDEBAR);
    SDL_RenderFillRect(Renderer, &MenuBar);
    SDL_RenderFillRect(Renderer, &Sidebar);
    SDL_SetRenderDrawColor(Renderer, THEME_ACCENT);
    SDL_RenderFillRect(Renderer, &StatusBar);

    SDL_SetRenderDrawColor(Renderer, THEME_CHROME);
    SDL_RenderFillRect(Renderer, &ActivityBar);

    SDL_SetRenderDrawColor(Renderer, THEME_BORDER);
    SDL_RenderLine(Renderer, 0, LAYOUT_MENU_HEIGHT, LayoutWidth, LAYOUT_MENU_HEIGHT);
    SDL_RenderLine(Renderer, LAYOUT_ACTIVITY_WIDTH, LAYOUT_MENU_HEIGHT, LAYOUT_ACTIVITY_WIDTH, StatusBar.y);
    SDL_RenderLine(Renderer, 0, StatusBar.y, LayoutWidth, StatusBar.y);

    ButtonDrawLabel(MenuLabel, 16.0f, &MenuBar);
    ExplorerRender(Renderer, &Sidebar, &Editor);
    ButtonDrawLabel(StatusLabel, 12.0f, &StatusBar);
    IconDrawFolder(Renderer, 12.0f, ActivityBar.y + 8.0f);

    SplitterRender(&SidebarSplitter, Renderer, &SidebarBounds);
    LayoutRenderMenu(Renderer);
}

VOID LayoutSetFont(TTF_Font *Font)
{
    ExplorerSetFont(Font);
    TTF_Text *Labels[] = {MenuLabel, StatusLabel, SettingsLabel, SettingsShortcut};

    for (INT32 Index = 0; Index < (INT32) SDL_arraysize(Labels); Index++)
    {
        if (Labels[Index])
        {
            TTF_SetTextFont(Labels[Index], Font);
        }
    }
}

VOID LayoutDestroy(VOID)
{
    SplitterCancelDrag(&SidebarSplitter);
    SettingsWindowDestroy();
    TTF_DestroyText(SettingsLabel);
    TTF_DestroyText(SettingsShortcut);
    TTF_DestroyText(MenuLabel);
    ExplorerDestroy();
    TTF_DestroyText(StatusLabel);
    IconDestroy();
    FontDestroy();

    SDL_SetCursor(SDL_GetDefaultCursor());

    if (ResizeCursor)
    {
        SDL_DestroyCursor(ResizeCursor);
        ResizeCursor = NULLPTR;
    }
}