// CStar/Source/Config/Settings.c
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#include <Config/Settings.h>
#include <SDL3/SDL.h>
#include <cJSON.h>

STATIC CHAR8 *SettingsGetPath(VOID)
{
    CHAR8 *Path = NULLPTR;

#ifdef CSTAR_PLATFORM_WINDOWS
    CONST CHAR8 *Base = SDL_getenv("APPDATA");

    if (Base && *Base)
    {
        SDL_asprintf(&Path, "%s/CStar/Settings.json", Base);
    }
#else
    CONST CHAR8 *Base = SDL_getenv("XDG_CONFIG_HOME");

    if (Base && *Base == '/')
    {
        SDL_asprintf(&Path, "%s/CStar/Settings.json", Base);
    }
    else
    {
        Base = SDL_getenv("HOME");

        if (Base && *Base)
        {
            SDL_asprintf(&Path, "%s/.config/CStar/Settings.json", Base);
        }
    }
#endif

    return Path;
}

STATIC INT32 SettingsGetDimension(CONST cJSON *Root, CONST CHAR8 *Key, INT32 Minimum, INT32 Default)
{
    CONST cJSON *Value = cJSON_GetObjectItemCaseSensitive(Root, Key);

    if (cJSON_IsNumber(Value) && Value->valuedouble >= Minimum && Value->valuedouble <= 16384 && Value->valuedouble == Value->valueint)
    {
        return Value->valueint;
    }

    return Default;
}

CSTAR_SETTINGS SettingsLoad(VOID)
{
    CSTAR_SETTINGS Settings = {1280, 800, TRUE, CSTAR_FONT_PRETENDARD_MONO, 0, CSTAR_ICON_SIZE_DEFAULT, {0}};
    CHAR8         *Path     = SettingsGetPath();

    if (!Path)
    {
        return Settings;
    }

    USIZE  Size;
    CHAR8 *Data = SDL_LoadFile(Path, &Size);

    if (Data)
    {
        CONST CHAR8 *End  = NULLPTR;
        cJSON       *Root = cJSON_ParseWithLengthOpts(Data, Size + 1, &End, TRUE);

        if (cJSON_IsObject(Root) && End == Data + Size)
        {
            CONST cJSON *VSync = cJSON_GetObjectItemCaseSensitive(Root, "VSync");

            Settings.Width  = SettingsGetDimension(Root, "Width", 640, Settings.Width);
            Settings.Height = SettingsGetDimension(Root, "Height", 480, Settings.Height);

            Settings.IconSize = SettingsGetDimension(Root, "IconSize", CSTAR_ICON_SIZE_MIN, CSTAR_ICON_SIZE_DEFAULT);

            if (Settings.IconSize > CSTAR_ICON_SIZE_MAX)
            {
                Settings.IconSize = CSTAR_ICON_SIZE_DEFAULT;
            }

            Settings.Font = SettingsGetDimension(Root, "Font", CSTAR_FONT_PRETENDARD_MONO, Settings.Font);

            if (Settings.Font > CSTAR_FONT_JETBRAINS_MONO)
            {
                Settings.Font = CSTAR_FONT_PRETENDARD_MONO;
            }

            CONST cJSON *FontPath = cJSON_GetObjectItemCaseSensitive(Root, "FontPath");

            if (cJSON_IsString(FontPath) && SDL_strlen(FontPath->valuestring) < sizeof(Settings.FontPath))
            {
                SDL_strlcpy(Settings.FontPath, FontPath->valuestring, sizeof(Settings.FontPath));
                CONST cJSON *Face = cJSON_GetObjectItemCaseSensitive(Root, "FontFace");

                if (cJSON_IsNumber(Face) && Face->valuedouble >= 0 && Face->valuedouble == Face->valueint)
                {
                    Settings.FontFace = Face->valueint;
                }
            }

            if (cJSON_IsBool(VSync))
            {
                Settings.VSync = cJSON_IsTrue(VSync);
            }
        }
        else
        {
            SDL_Log("Invalid settings file: %s", Path);
        }

        cJSON_Delete(Root);
        SDL_free(Data);
    }

    SDL_free(Path);
    return Settings;
}

STATIC cJSON *SettingsLoadForUpdate(CONST CHAR8 *Path)
{
    SDL_PathInfo Info;
    USIZE        Size;
    CHAR8       *Data = SDL_LoadFile(Path, &Size);

    if (!Data)
    {
        return SDL_GetPathInfo(Path, &Info) ? NULLPTR : cJSON_CreateObject();
    }

    CONST CHAR8 *End  = NULLPTR;
    cJSON       *Root = cJSON_ParseWithLengthOpts(Data, Size + 1, &End, TRUE);

    if (!cJSON_IsObject(Root) || End != Data + Size)
    {
        cJSON_Delete(Root);
        Root = NULLPTR;
    }

    SDL_free(Data);
    return Root;
}

BOOLEAN SettingsSaveAppearance(CONST CHAR8 *FontPath, INT32 FontFace, INT32 IconSize)
{
    CHAR8  *Path = SettingsGetPath();
    BOOLEAN Saved = FALSE;

    if (!Path)
    {
        return FALSE;
    }

    if ((FontPath && (!*FontPath || SDL_strlen(FontPath) >= sizeof(((CSTAR_SETTINGS *) 0)->FontPath))) || IconSize < CSTAR_ICON_SIZE_MIN || IconSize > CSTAR_ICON_SIZE_MAX)
    {
        SDL_free(Path);
        return FALSE;
    }

    cJSON *Root = SettingsLoadForUpdate(Path);

    if (Root)
    {
        cJSON_DeleteItemFromObjectCaseSensitive(Root, "IconSize");
        BOOLEAN Added = cJSON_AddNumberToObject(Root, "IconSize", IconSize) != NULLPTR;

        if (FontPath && Added)
        {
            cJSON_DeleteItemFromObjectCaseSensitive(Root, "FontPath");
            cJSON_DeleteItemFromObjectCaseSensitive(Root, "FontFace");
            Added = cJSON_AddStringToObject(Root, "FontPath", FontPath) && cJSON_AddNumberToObject(Root, "FontFace", FontFace);
        }

        CHAR8 *Json   = Added ? cJSON_Print(Root) : NULLPTR;
        CHAR8 *Temp = NULLPTR;
        CHAR8 *Slash = SDL_strrchr(Path, '/');

        if (Json && Slash)
        {
            *Slash = 0;
            BOOLEAN DirectoryReady = SDL_CreateDirectory(Path);
            *Slash = '/';

            if (DirectoryReady && SDL_asprintf(&Temp, "%s.%llu.tmp", Path, (ULLONG) SDL_GetTicksNS()) >= 0)
            {
                Saved = SDL_SaveFile(Temp, Json, SDL_strlen(Json)) && SDL_RenamePath(Temp, Path);

                if (!Saved)
                {
                    SDL_RemovePath(Temp);
                }
            }
        }

        SDL_free(Temp);
        cJSON_free(Json);
        cJSON_Delete(Root);
    }

    SDL_free(Path);
    return Saved;
}
