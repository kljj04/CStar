// CStar/Source/UI/Explorer.c
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#include <UI/Explorer.h>
#include <Config/Settings.h>
#include <Graphics/Icon.h>
#include <UI/Components/Button.h>
#include <UI/Theme.h>
#include <string.h>

#define EXPLORER_ROW_HEIGHT 26.0f
#define EXPLORER_TREE_ROW_HEIGHT 30.0f
#define EXPLORER_HEADER     48.0f
#define EXPLORER_TREE_HEADER 74.0f
#define EXPLORER_FILE_LIMIT (2 * 1024 * 1024)

typedef struct
{
    CHAR8   *Path;
    CHAR8   *Name;
    INT32    Depth;
    BOOLEAN  Directory;
    BOOLEAN  Expanded;
} EXPLORER_ENTRY;

typedef struct
{
    EXPLORER_ENTRY *Entries;
    INT32           Count;
    INT32           Capacity;
    INT32           Depth;
} EXPLORER_LIST;

STATIC EXPLORER_LIST Tree;
STATIC CHAR8        *RootPath;
STATIC CHAR8        *FileData;
STATIC CHAR8       **Lines;
STATIC INT32         LineCount;
STATIC INT32         TreeFirst;
STATIC INT32         TreeIconSize;
STATIC INT32         FileFirst;
STATIC INT32         Selected = -1;
STATIC UINT32        DialogEvent;
STATIC BOOLEAN       DialogPending;
STATIC TTF_Text     *OpenLabel;
STATIC TTF_Text     *RootLabel;
STATIC TTF_Text     *DocumentTitle;
STATIC TTF_Text     *RowText;
STATIC TTF_Text     *FolderClosed;
STATIC TTF_Text     *FolderOpen;
STATIC TTF_Text     *LineText;

STATIC VOID ExplorerFreeEntries(EXPLORER_ENTRY *Entries, INT32 Count)
{
    for (INT32 Index = 0; Index < Count; Index++)
    {
        SDL_free(Entries[Index].Path);
        SDL_free(Entries[Index].Name);
    }
}

STATIC BOOLEAN ExplorerReserve(EXPLORER_LIST *List, INT32 Count)
{
    if (Count <= List->Capacity)
    {
        return TRUE;
    }

    INT32 Capacity = SDL_max(32, SDL_max(List->Capacity + List->Capacity / 2, Count));
    EXPLORER_ENTRY *Entries = SDL_realloc(List->Entries, (USIZE) Capacity * sizeof(*Entries));

    if (!Entries)
    {
        return FALSE;
    }

    List->Capacity = Capacity;
    List->Entries  = Entries;
    return TRUE;
}

STATIC SDL_EnumerationResult SDLCALL ExplorerReadEntry(VOID *Data, CONST CHAR8 *Directory, CONST CHAR8 *Name)
{
    EXPLORER_LIST *List = Data;
    CHAR8 *Path = NULLPTR;
    SDL_PathInfo Info;

    if (!SDL_strcmp(Name, ".git"))
    {
        return SDL_ENUM_CONTINUE;
    }

    USIZE Length = SDL_strlen(Directory);
    BOOLEAN HasSeparator = Length && (Directory[Length - 1] == '/' || Directory[Length - 1] == '\\');

    if (SDL_asprintf(&Path, "%s%s%s", Directory, HasSeparator ? "" : "/", Name) < 0)
    {
        return SDL_ENUM_FAILURE;
    }

    if (!SDL_GetPathInfo(Path, &Info) || (Info.type != SDL_PATHTYPE_DIRECTORY && Info.type != SDL_PATHTYPE_FILE))
    {
        SDL_free(Path);
        return SDL_ENUM_CONTINUE;
    }

    CHAR8 *Copy = SDL_strdup(Name);

    if (!Copy || !ExplorerReserve(List, List->Count + 1))
    {
        SDL_free(Copy);
        SDL_free(Path);
        return SDL_ENUM_FAILURE;
    }

    List->Entries[List->Count++] = (EXPLORER_ENTRY) {Path, Copy, List->Depth, Info.type == SDL_PATHTYPE_DIRECTORY, FALSE};
    return SDL_ENUM_CONTINUE;
}

STATIC INT32 SDLCALL ExplorerCompare(CONST VOID *Left, CONST VOID *Right)
{
    CONST EXPLORER_ENTRY *A = Left;
    CONST EXPLORER_ENTRY *B = Right;

    if (A->Directory != B->Directory)
    {
        return A->Directory ? -1 : 1;
    }

    return SDL_strcasecmp(A->Name, B->Name);
}

STATIC BOOLEAN ExplorerReadDirectory(CONST CHAR8 *Path, INT32 Depth, EXPLORER_LIST *List)
{
    List->Depth = Depth;

    if (SDL_EnumerateDirectory(Path, ExplorerReadEntry, List))
    {
        if (List->Count > 1)
        {
            SDL_qsort(List->Entries, (USIZE) List->Count, sizeof(*List->Entries), ExplorerCompare);
        }

        return TRUE;
    }

    ExplorerFreeEntries(List->Entries, List->Count);
    SDL_free(List->Entries);
    *List = (EXPLORER_LIST) {0};
    return FALSE;
}

STATIC VOID ExplorerClearDocument(VOID)
{
    SDL_free(Lines);
    SDL_free(FileData);
    Lines = NULLPTR;
    FileData = NULLPTR;
    LineCount = 0;
    FileFirst = 0;
}

STATIC VOID ExplorerSetTitle(CONST CHAR8 *Title)
{
    if (DocumentTitle)
    {
        TTF_SetTextString(DocumentTitle, Title, 0);
    }
}

STATIC VOID ExplorerOpenFile(CONST EXPLORER_ENTRY *Entry)
{
    ExplorerClearDocument();
    SDL_IOStream *Stream = SDL_IOFromFile(Entry->Path, "rb");

    if (!Stream)
    {
        ExplorerSetTitle("Could not open file");
        return;
    }

    SINT64 Size = SDL_GetIOSize(Stream);

    if (Size < 0 || Size > EXPLORER_FILE_LIMIT)
    {
        SDL_CloseIO(Stream);
        ExplorerSetTitle("File cannot be previewed (2 MiB limit)");
        return;
    }

    FileData = SDL_malloc((USIZE) Size + 1);
    BOOLEAN Read = FileData && SDL_ReadIO(Stream, FileData, (USIZE) Size) == (USIZE) Size;
    SDL_CloseIO(Stream);

    if (!Read || memchr(FileData, 0, (USIZE) Size))
    {
        ExplorerClearDocument();
        ExplorerSetTitle("Could not read as text");
        return;
    }

    FileData[Size] = 0;
    INT32 Count = 1;

    for (SINT64 Index = 0; Index < Size; Index++)
    {
        if (FileData[Index] == '\n')
        {
            Count++;
        }
        else if (FileData[Index] == '\r' && (Index + 1 == Size || FileData[Index + 1] != '\n'))
        {
            FileData[Index] = '\n';
            Count++;
        }
    }

    Lines = SDL_malloc((USIZE) Count * sizeof(*Lines));

    if (!Lines)
    {
        ExplorerClearDocument();
        ExplorerSetTitle("Could not allocate file preview");
        return;
    }

    Lines[LineCount++] = FileData;

    for (SINT64 Index = 0; Index < Size; Index++)
    {
        if (FileData[Index] == '\n')
        {
            FileData[Index] = 0;

            if (Index > 0 && FileData[Index - 1] == '\r')
            {
                FileData[Index - 1] = 0;
            }

            Lines[LineCount++] = FileData + Index + 1;
        }
    }

    ExplorerSetTitle(Entry->Name);
}

STATIC VOID ExplorerToggleDirectory(INT32 Index)
{
    EXPLORER_ENTRY *Entry = &Tree.Entries[Index];
    INT32 Start = Index + 1;

    if (Entry->Expanded)
    {
        INT32 End = Start;

        while (End < Tree.Count && Tree.Entries[End].Depth > Entry->Depth)
        {
            End++;
        }

        ExplorerFreeEntries(Tree.Entries + Start, End - Start);
        SDL_memmove(Tree.Entries + Start, Tree.Entries + End, (USIZE) (Tree.Count - End) * sizeof(*Tree.Entries));
        Tree.Count -= End - Start;
        Entry->Expanded = FALSE;

        if (Selected >= Start && Selected < End)
        {
            Selected = -1;
        }
        else if (Selected >= End)
        {
            Selected -= End - Start;
        }

        return;
    }

    EXPLORER_LIST Children = {0};

    if (!ExplorerReadDirectory(Entry->Path, Entry->Depth + 1, &Children))
    {
        SDL_Log("Could not read folder: %s", Entry->Path);
        return;
    }

    if (ExplorerReserve(&Tree, Tree.Count + Children.Count))
    {
        if (Children.Count > 0)
        {
            SDL_memmove(Tree.Entries + Start + Children.Count, Tree.Entries + Start, (USIZE) (Tree.Count - Start) * sizeof(*Tree.Entries));
            SDL_memcpy(Tree.Entries + Start, Children.Entries, (USIZE) Children.Count * sizeof(*Tree.Entries));
            Tree.Count += Children.Count;

            if (Selected >= Start)
            {
                Selected += Children.Count;
            }
        }

        Tree.Entries[Index].Expanded = TRUE;
    }
    else
    {
        ExplorerFreeEntries(Children.Entries, Children.Count);
    }

    SDL_free(Children.Entries);
}

STATIC VOID SDLCALL ExplorerFolderChosen(VOID *Data, CONST CHAR8 *CONST *Paths, INT32 Filter)
{
    (VOID) Data;
    (VOID) Filter;
    SDL_Event Event = {0};

    Event.type = DialogEvent;
    Event.user.code = Paths ? 0 : 1;
    Event.user.data1 = Paths && Paths[0] ? SDL_strdup(Paths[0]) : NULLPTR;

    if (!SDL_PushEvent(&Event))
    {
        SDL_free(Event.user.data1);
    }
}

VOID ExplorerInit(VOID)
{
    TreeIconSize = SettingsLoad().IconSize;
    DialogEvent = SDL_RegisterEvents(1);
    OpenLabel = FontCreateText("Open Folder...");
    RootLabel = FontCreateText(" ");
    DocumentTitle = FontCreateText("Select a file to preview");
    RowText = FontCreateText(" ");
    FolderClosed = FontCreateSmallIconText("\uF054");
    FolderOpen = FontCreateSmallIconText("\uF078");
    LineText = FontCreateText(" ");
}

BOOLEAN ExplorerHandleDialog(CONST SDL_Event *Event)
{
    if (!DialogEvent || Event->type != DialogEvent)
    {
        return FALSE;
    }

    DialogPending = FALSE;
    CHAR8 *Path = Event->user.data1;

    if (!Path)
    {
        if (Event->user.code)
        {
            ExplorerSetTitle("Could not open folder chooser");
        }

        return TRUE;
    }

    EXPLORER_LIST NewTree = {0};

    if (ExplorerReadDirectory(Path, 0, &NewTree))
    {
        ExplorerFreeEntries(Tree.Entries, Tree.Count);
        SDL_free(Tree.Entries);
        SDL_free(RootPath);
        Tree = NewTree;
        RootPath = Path;

        if (RootLabel)
        {
            USIZE End = SDL_strlen(Path);

            while (End > 0 && (Path[End - 1] == '/' || Path[End - 1] == '\\'))
            {
                End--;
            }

            USIZE Start = End;

            while (Start > 0 && Path[Start - 1] != '/' && Path[Start - 1] != '\\')
            {
                Start--;
            }

            if (End > Start)
            {
                TTF_SetTextString(RootLabel, Path + Start, End - Start);
            }
            else
            {
                TTF_SetTextString(RootLabel, Path, 0);
            }
        }

        TreeFirst = 0;
        Selected = -1;
        ExplorerClearDocument();
        ExplorerSetTitle("Select a file to preview");
    }
    else
    {
        ExplorerSetTitle("Could not read selected folder");
        SDL_free(Path);
    }

    return TRUE;
}

STATIC INT32 ExplorerMaxFirst(INT32 Count, FLOAT32 Height, FLOAT32 RowHeight)
{
    INT32 Visible = SDL_max(1, (INT32) (Height / RowHeight));

    return SDL_max(0, Count - Visible);
}

STATIC SDL_FRect ExplorerOpenButton(CONST SDL_FRect *Sidebar)
{
    return (SDL_FRect) {Sidebar->x + 6.0f, Sidebar->y + 6.0f, Sidebar->w - 12.0f, 34.0f};
}

BOOLEAN ExplorerHandleEvent(SDL_Window *Window, CONST SDL_Event *Event, CONST SDL_FRect *Sidebar, CONST SDL_FRect *Editor)
{
    SDL_FRect OpenButton = ExplorerOpenButton(Sidebar);
    BOOLEAN Request = Event->type == SDL_EVENT_KEY_DOWN && !Event->key.repeat && Event->key.key == SDLK_O && (Event->key.mod & SDL_KMOD_CTRL);

    if (Event->type == SDL_EVENT_MOUSE_BUTTON_DOWN && Event->button.button == SDL_BUTTON_LEFT)
    {
        SDL_FPoint Point = {Event->button.x, Event->button.y};
        Request = SDL_PointInRectFloat(&Point, &OpenButton);

        if (!Request && SDL_PointInRectFloat(&Point, Sidebar) && Point.y >= Sidebar->y + EXPLORER_TREE_HEADER)
        {
            INT32 Index = TreeFirst + (INT32) ((Point.y - Sidebar->y - EXPLORER_TREE_HEADER) / EXPLORER_TREE_ROW_HEIGHT);

            if (Index < Tree.Count)
            {
                EXPLORER_ENTRY *Entry = &Tree.Entries[Index];

                if (Entry->Directory)
                {
                    ExplorerToggleDirectory(Index);
                }
                else
                {
                    Selected = Index;
                    ExplorerOpenFile(Entry);
                }
            }

            return TRUE;
        }
    }

    if (Request)
    {
        if (DialogEvent && !DialogPending)
        {
            DialogPending = TRUE;
            SDL_ShowOpenFolderDialog(ExplorerFolderChosen, NULLPTR, Window, RootPath, FALSE);
        }

        return TRUE;
    }

    if (Event->type == SDL_EVENT_MOUSE_WHEEL)
    {
        SDL_FPoint Point = {Event->wheel.mouse_x, Event->wheel.mouse_y};
        FLOAT32 Wheel = Event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -Event->wheel.y : Event->wheel.y;
        INT32 Delta = (INT32) SDL_roundf(Wheel * 3.0f);

        if (SDL_PointInRectFloat(&Point, Sidebar))
        {
            TreeFirst = SDL_clamp(TreeFirst - Delta, 0, ExplorerMaxFirst(Tree.Count, Sidebar->h - EXPLORER_TREE_HEADER, EXPLORER_TREE_ROW_HEIGHT));
            return TRUE;
        }

        if (SDL_PointInRectFloat(&Point, Editor))
        {
            FileFirst = SDL_clamp(FileFirst - Delta, 0, ExplorerMaxFirst(LineCount, Editor->h - EXPLORER_HEADER, EXPLORER_ROW_HEIGHT));
            return TRUE;
        }
    }

    return FALSE;
}

VOID ExplorerSetIconSize(INT32 Size)
{
    TreeIconSize = SDL_clamp(Size, CSTAR_ICON_SIZE_MIN, CSTAR_ICON_SIZE_MAX);
}

STATIC VOID ExplorerRenderTree(SDL_Renderer *Renderer, CONST SDL_FRect *Sidebar)
{
    SDL_FRect Button = ExplorerOpenButton(Sidebar);
    BOOLEAN Held;
    BOOLEAN Hovered = ButtonIsHovered(Renderer, &Button, &Held);

    ButtonDrawSurface(Renderer, &Button, FALSE, TRUE, Hovered, Hovered && Held);
    ButtonDrawLabel(OpenLabel, Button.x + 8.0f, &Button);
    FontDraw(RootLabel, Sidebar->x + 8.0f, Sidebar->y + 45.0f);

    INT32 IconSize = TreeIconSize;
    TreeFirst = SDL_min(TreeFirst, ExplorerMaxFirst(Tree.Count, Sidebar->h - EXPLORER_TREE_HEADER, EXPLORER_TREE_ROW_HEIGHT));

    for (INT32 Index = TreeFirst; Index < Tree.Count; Index++)
    {
        CONST EXPLORER_ENTRY *Entry = &Tree.Entries[Index];
        FLOAT32 Y = Sidebar->y + EXPLORER_TREE_HEADER + (FLOAT32) (Index - TreeFirst) * EXPLORER_TREE_ROW_HEIGHT;

        if (Y >= Sidebar->y + Sidebar->h)
        {
            break;
        }

        if (Index == Selected)
        {
            SDL_FRect Row = {Sidebar->x, Y, Sidebar->w, EXPLORER_TREE_ROW_HEIGHT};
            SDL_SetRenderDrawColor(Renderer, THEME_SELECTION);
            SDL_RenderFillRect(Renderer, &Row);
        }

        FLOAT32 X = Sidebar->x + 8.0f + (FLOAT32) Entry->Depth * 15.0f;

        SDL_FRect RowBounds = {X, Y, Sidebar->w, EXPLORER_TREE_ROW_HEIGHT};

        if (Entry->Directory)
        {
            ButtonDrawLabel(Entry->Expanded ? FolderOpen : FolderClosed, X, &RowBounds);
        }

        IconDrawExplorerEntry(Renderer, Entry->Name, Entry->Directory, Entry->Expanded, X + 15.0f, Y + (EXPLORER_TREE_ROW_HEIGHT - (FLOAT32) IconSize) * 0.5f, IconSize);

        if (RowText && TTF_SetTextString(RowText, Entry->Name, 0))
        {
            ButtonDrawLabel(RowText, X + 21.0f + (FLOAT32) IconSize, &RowBounds);
        }
    }
}

STATIC VOID ExplorerRenderFile(CONST SDL_FRect *Editor)
{
    FontDraw(DocumentTitle, Editor->x + 12.0f, Editor->y + 10.0f);
    FileFirst = SDL_min(FileFirst, ExplorerMaxFirst(LineCount, Editor->h - EXPLORER_HEADER, EXPLORER_ROW_HEIGHT));

    for (INT32 Index = FileFirst; LineText && Index < LineCount; Index++)
    {
        FLOAT32 Y = Editor->y + EXPLORER_HEADER + (FLOAT32) (Index - FileFirst) * EXPLORER_ROW_HEIGHT;

        if (Y >= Editor->y + Editor->h)
        {
            break;
        }

        CHAR8 Label[4096];
        USIZE Out = 0;

        for (CONST CHAR8 *In = Lines[Index]; *In && Out < sizeof(Label) - 4; In++)
        {
            if (*In == '\t')
            {
                USIZE Spaces = 4 - Out % 4;
                SDL_memset(Label + Out, ' ', Spaces);
                Out += Spaces;
            }
            else
            {
                Label[Out++] = *In;
            }
        }

        Label[Out] = 0;

        if (Out > 0 && TTF_SetTextString(LineText, Label, Out))
        {
            FontDraw(LineText, Editor->x + 12.0f, Y);
        }
    }
}

VOID ExplorerRender(SDL_Renderer *Renderer, CONST SDL_FRect *Sidebar, CONST SDL_FRect *Editor)
{
    SDL_Rect SidebarClip = {(INT32) Sidebar->x, (INT32) Sidebar->y, (INT32) Sidebar->w, (INT32) Sidebar->h};
    SDL_Rect EditorClip  = {(INT32) Editor->x, (INT32) Editor->y, (INT32) Editor->w, (INT32) Editor->h};

    SDL_SetRenderClipRect(Renderer, &SidebarClip);
    ExplorerRenderTree(Renderer, Sidebar);
    SDL_SetRenderClipRect(Renderer, &EditorClip);
    ExplorerRenderFile(Editor);
    SDL_SetRenderClipRect(Renderer, NULLPTR);
}

VOID ExplorerSetFont(TTF_Font *Font)
{
    TTF_Text *Labels[] = {OpenLabel, RootLabel, DocumentTitle, RowText, LineText};

    for (INT32 Index = 0; Index < (INT32) SDL_arraysize(Labels); Index++)
    {
        if (Labels[Index])
        {
            TTF_SetTextFont(Labels[Index], Font);
        }
    }
}

VOID ExplorerDestroy(VOID)
{
    if (DialogEvent)
    {
        SDL_Event Event;

        while (SDL_PeepEvents(&Event, 1, SDL_GETEVENT, DialogEvent, DialogEvent) > 0)
        {
            SDL_free(Event.user.data1);
        }
    }

    ExplorerClearDocument();
    ExplorerFreeEntries(Tree.Entries, Tree.Count);
    SDL_free(Tree.Entries);
    SDL_free(RootPath);
    TTF_DestroyText(OpenLabel);
    TTF_DestroyText(RootLabel);
    TTF_DestroyText(DocumentTitle);
    TTF_DestroyText(RowText);
    TTF_DestroyText(FolderClosed);
    TTF_DestroyText(FolderOpen);
    TTF_DestroyText(LineText);
}
