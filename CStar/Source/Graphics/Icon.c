// CStar/Source/Graphics/Icon.c
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#include <Graphics/Icon.h>
#include <UI/Theme.h>

#include <SDL3_image/SDL_image.h>
#include <cJSON.h>

#define ICON_FOLDER_SIZE 24
#define ICON_MENU_SIZE   20

#define ICON_ASSET_ROOT "CStar/Assets/Icons/"

typedef struct ICON_CACHE_ENTRY
{
    CONST CHAR8             *Path;
    INT32                    Size;
    SDL_Texture             *Texture;
    struct ICON_CACHE_ENTRY *Next;
} ICON_CACHE_ENTRY;

STATIC cJSON            *IconRules;
STATIC ICON_CACHE_ENTRY *TreeIcons;
STATIC SDL_Texture *FolderTexture;
STATIC SDL_Texture *MoreTexture;
STATIC SDL_Texture *SettingsTexture;

STATIC SDL_Texture *IconLoad(SDL_Renderer *Renderer, CONST CHAR8 *Path, INT32 Size)
{
    CHAR8 *Svg = SDL_LoadFile(Path, NULLPTR);

    if (!Svg)
    {
        SDL_Log("Could not read icon %s: %s", Path, SDL_GetError());
        return NULLPTR;
    }

    CHAR8       *Tinted = NULLPTR;
    CONST CHAR8 *Color  = SDL_strstr(Svg, "currentColor");

    if (Color)
    {
        SDL_asprintf(&Tinted, "%.*s" THEME_ICON_COLOR "%s", (INT32) (Color - Svg), Svg, Color + sizeof("currentColor") - 1);
    }

    CONST CHAR8 *Data    = Tinted ? Tinted : Svg;
    SDL_IOStream *Source = SDL_IOFromConstMem(Data, SDL_strlen(Data));
    SDL_Texture  *Result = NULLPTR;

    if (Source)
    {
        SDL_Surface *Surface = IMG_LoadSizedSVG_IO(Source, Size, Size);

        if (Surface)
        {
            Result = SDL_CreateTextureFromSurface(Renderer, Surface);
            SDL_DestroySurface(Surface);
        }

        SDL_CloseIO(Source);
    }

    if (!Result)
    {
        SDL_Log("Could not load icon %s: %s", Path, SDL_GetError());
    }

    SDL_free(Tinted);
    SDL_free(Svg);
    return Result;
}

STATIC VOID IconDraw(SDL_Renderer *Renderer, SDL_Texture *Texture, FLOAT32 X, FLOAT32 Y, FLOAT32 Size)
{
    if (Texture)
    {
        SDL_FRect Rect = {SDL_roundf(X), SDL_roundf(Y), Size, Size};

        SDL_RenderTexture(Renderer, Texture, NULLPTR, &Rect);
    }
}

VOID IconInit(SDL_Renderer *Renderer)
{
    CHAR8 *Mapping = SDL_LoadFile(ICON_ASSET_ROOT "Icons.json", NULLPTR);

    if (Mapping)
    {
        IconRules = cJSON_ParseWithOpts(Mapping, NULLPTR, TRUE);
        SDL_free(Mapping);
    }

    if (!cJSON_IsObject(IconRules))
    {
        SDL_Log("Could not load explorer icon mappings");
    }


    FolderTexture   = IconLoad(Renderer, ICON_ASSET_ROOT "AtomMaterialIcons/folders/folder.svg", ICON_FOLDER_SIZE);
    MoreTexture     = IconLoad(Renderer, "CStar/Assets/Icons/UIIcons/ellipsis-vertical.svg", ICON_MENU_SIZE);
    SettingsTexture = IconLoad(Renderer, ICON_ASSET_ROOT "AtomMaterialIcons/ui/settings-gear.svg", ICON_MENU_SIZE);
}

VOID IconDrawFolder(SDL_Renderer *Renderer, FLOAT32 X, FLOAT32 Y)
{
    IconDraw(Renderer, FolderTexture, X, Y, ICON_FOLDER_SIZE);
}

VOID IconDrawMore(SDL_Renderer *Renderer, FLOAT32 X, FLOAT32 Y)
{
    IconDraw(Renderer, MoreTexture, X, Y, ICON_MENU_SIZE);
}

VOID IconDrawSettings(SDL_Renderer *Renderer, FLOAT32 X, FLOAT32 Y)
{
    IconDraw(Renderer, SettingsTexture, X, Y, ICON_MENU_SIZE);
}

STATIC SDL_Texture *IconGetTreeTexture(SDL_Renderer *Renderer, CONST CHAR8 *Path, INT32 Size)
{
    if (!Path || !*Path)
    {
        return NULLPTR;
    }

    for (ICON_CACHE_ENTRY *Entry = TreeIcons; Entry; Entry = Entry->Next)
    {
        if (Entry->Size == Size && !SDL_strcmp(Entry->Path, Path))
        {
            return Entry->Texture;
        }
    }

    ICON_CACHE_ENTRY *Entry = SDL_malloc(sizeof(*Entry));
    CHAR8 *FullPath = NULLPTR;

    if (!Entry || SDL_asprintf(&FullPath, "%s%s", ICON_ASSET_ROOT, Path) < 0)
    {
        SDL_free(Entry);
        return NULLPTR;
    }

    *Entry = (ICON_CACHE_ENTRY) {Path, Size, IconLoad(Renderer, FullPath, Size), TreeIcons};
    TreeIcons = Entry;
    SDL_free(FullPath);
    return Entry->Texture;
}

VOID IconDrawExplorerEntry(SDL_Renderer *Renderer, CONST CHAR8 *Name, BOOLEAN Directory, BOOLEAN Expanded, FLOAT32 X, FLOAT32 Y, INT32 Size)
{
    CONST cJSON *Defaults = cJSON_GetObjectItemCaseSensitive(IconRules, "Defaults");
    CONST CHAR8 *DefaultKey = Directory ? (Expanded ? "FolderOpen" : "Folder") : "File";
    CONST CHAR8 *DefaultPath = Directory ? "UIIcons/folder-outline-compact.svg" : "AtomMaterialIcons/files/file.svg";
    CONST CHAR8 *Path = NULLPTR;

    if (Directory)
    {
        CONST cJSON *Folders = cJSON_GetObjectItemCaseSensitive(IconRules, "Folders");
        CONST cJSON *Folder = cJSON_GetObjectItem(Folders, Name);

        Path = cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(Folder, Expanded ? "Open" : "Closed"));
    }
    else
    {
        CONST cJSON *Files = cJSON_GetObjectItemCaseSensitive(IconRules, "Files");
        CONST cJSON *Extensions = cJSON_GetObjectItemCaseSensitive(IconRules, "Extensions");

        Path = cJSON_GetStringValue(cJSON_GetObjectItem(Files, Name));

        for (CONST CHAR8 *Dot = SDL_strchr(Name, '.'); !Path && Dot; Dot = SDL_strchr(Dot + 1, '.'))
        {
            if (Dot != Name && Dot[1])
            {
                Path = cJSON_GetStringValue(cJSON_GetObjectItem(Extensions, Dot + 1));
            }
        }
    }

    SDL_Texture *Texture = IconGetTreeTexture(Renderer, Path, Size);

    if (!Texture)
    {
        Texture = IconGetTreeTexture(Renderer, cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(Defaults, DefaultKey)), Size);
    }

    IconDraw(Renderer, Texture ? Texture : IconGetTreeTexture(Renderer, DefaultPath, Size), X, Y, (FLOAT32) Size);
}

VOID IconDestroy(VOID)
{
    while (TreeIcons)
    {
        ICON_CACHE_ENTRY *Entry = TreeIcons;

        TreeIcons = Entry->Next;
        SDL_DestroyTexture(Entry->Texture);
        SDL_free(Entry);
    }

    cJSON_Delete(IconRules);
    IconRules = NULLPTR;

    SDL_DestroyTexture(FolderTexture);
    SDL_DestroyTexture(MoreTexture);
    SDL_DestroyTexture(SettingsTexture);
    FolderTexture   = NULLPTR;
    MoreTexture     = NULLPTR;
    SettingsTexture = NULLPTR;
}
