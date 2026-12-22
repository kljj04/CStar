// CStar/Source/Graphics/FontCatalog.c
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#include <Graphics/FontCatalog.h>
#include <SDL3/SDL.h>

#ifdef CSTAR_PLATFORM_LINUX
#include <fontconfig/fontconfig.h>
#endif

STATIC VOID FontCatalogAdd(FONT_CATALOG *Catalog, CONST CHAR8 *Name, CONST CHAR8 *Path, INT32 Face)
{
    if (Catalog->Count == Catalog->Capacity)
    {
        INT32       Capacity = Catalog->Capacity ? Catalog->Capacity * 2 : 32;
        FONT_ENTRY *Entries  = SDL_realloc(Catalog->Entries, (USIZE) Capacity * sizeof(*Entries));

        if (!Entries)
        {
            return;
        }

        Catalog->Entries  = Entries;
        Catalog->Capacity = Capacity;
    }

    FONT_ENTRY Entry = {SDL_strdup(Name), SDL_strdup(Path), Face};

    if (Entry.Name && Entry.Path)
    {
        Catalog->Entries[Catalog->Count++] = Entry;
    }
    else
    {
        SDL_free(Entry.Name);
        SDL_free(Entry.Path);
    }
}

STATIC INT32 SDLCALL FontCatalogCompare(CONST VOID *Left, CONST VOID *Right)
{
    CONST FONT_ENTRY *A = Left;
    CONST FONT_ENTRY *B = Right;

    return SDL_strcasecmp(A->Name, B->Name);
}

#ifdef CSTAR_PLATFORM_LINUX
STATIC VOID FontCatalogLoadSystem(FONT_CATALOG *Catalog)
{
    FcConfig    *Config  = FcInitLoadConfigAndFonts();
    FcPattern   *Pattern = FcPatternCreate();
    FcObjectSet *Objects = FcObjectSetBuild(FC_FULLNAME, FC_FAMILY, FC_FILE, FC_INDEX, NULLPTR);
    FcFontSet   *Fonts   = Config && Pattern && Objects ? FcFontList(Config, Pattern, Objects) : NULLPTR;

    if (Fonts)
    {
        for (INT32 Index = 0; Index < Fonts->nfont; Index++)
        {
            FcPattern *Font = Fonts->fonts[Index];
            FcChar8   *Name;
            FcChar8   *Path;
            INT32      Face = 0;

            if (FcPatternGetString(Font, FC_FILE, 0, &Path) != FcResultMatch)
            {
                continue;
            }

            if (FcPatternGetString(Font, FC_FULLNAME, 0, &Name) != FcResultMatch && FcPatternGetString(Font, FC_FAMILY, 0, &Name) != FcResultMatch)
            {
                continue;
            }

            FcPatternGetInteger(Font, FC_INDEX, 0, &Face);
            FontCatalogAdd(Catalog, (CONST CHAR8 *) Name, (CONST CHAR8 *) Path, Face);
        }

        FcFontSetDestroy(Fonts);
    }

    if (Objects)
    {
        FcObjectSetDestroy(Objects);
    }

    if (Pattern)
    {
        FcPatternDestroy(Pattern);
    }

    if (Config)
    {
        FcConfigDestroy(Config);
    }
}
#else
STATIC SDL_EnumerationResult SDLCALL FontCatalogReadFile(VOID *Data, CONST CHAR8 *Directory, CONST CHAR8 *Name)
{
    CONST CHAR8 *Ext = SDL_strrchr(Name, '.');
    CHAR8       *Path = NULLPTR;

    if (Ext && (!SDL_strcasecmp(Ext, ".ttf") || !SDL_strcasecmp(Ext, ".otf") || !SDL_strcasecmp(Ext, ".ttc") || !SDL_strcasecmp(Ext, ".otc")) && SDL_asprintf(&Path, "%s%s", Directory, Name) >= 0)
    {
        FontCatalogAdd(Data, Name, Path, 0);
        SDL_free(Path);
    }

    return SDL_ENUM_CONTINUE;
}

STATIC VOID FontCatalogLoadDirectory(FONT_CATALOG *Catalog, CONST CHAR8 *Base, CONST CHAR8 *Suffix)
{
    CHAR8 *Path = NULLPTR;

    if (Base && *Base && SDL_asprintf(&Path, "%s/%s", Base, Suffix) >= 0)
    {
        SDL_EnumerateDirectory(Path, FontCatalogReadFile, Catalog);
        SDL_free(Path);
    }
}

STATIC VOID FontCatalogLoadSystem(FONT_CATALOG *Catalog)
{
    FontCatalogLoadDirectory(Catalog, SDL_getenv("WINDIR"), "Fonts");
    FontCatalogLoadDirectory(Catalog, SDL_getenv("LOCALAPPDATA"), "Microsoft/Windows/Fonts");
}
#endif

VOID FontCatalogLoad(FONT_CATALOG *Catalog)
{
    FontCatalogAdd(Catalog, "PretendardMono NF Compact", "CStar/Assets/Fonts/JetBrainsPretendardMonoNF/JetBrains-PretendardMono_NerdFont_Compact_SemiBold.ttf", 0);
    FontCatalogAdd(Catalog, "JetBrains Mono NF", "CStar/Assets/Fonts/JetBrainsMonoNF/JetBrainsMonoNerdFont-Regular.ttf", 0);

    INT32 Bundled = Catalog->Count;

    FontCatalogLoadSystem(Catalog);

    if (Catalog->Count > Bundled)
    {
        SDL_qsort(Catalog->Entries + Bundled, (USIZE) (Catalog->Count - Bundled), sizeof(*Catalog->Entries), FontCatalogCompare);
    }
}

VOID FontCatalogDestroy(FONT_CATALOG *Catalog)
{
    for (INT32 Index = 0; Index < Catalog->Count; Index++)
    {
        SDL_free(Catalog->Entries[Index].Name);
        SDL_free(Catalog->Entries[Index].Path);
    }

    SDL_free(Catalog->Entries);
    *Catalog = (FONT_CATALOG) {0};
}
