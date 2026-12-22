// CStar/Include/Graphics/FontCatalog.h
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#pragma once

#include <Types.h>

typedef struct
{
    CHAR8 *Name;
    CHAR8 *Path;
    INT32 Face;
} FONT_ENTRY;

typedef struct
{
    FONT_ENTRY *Entries;
    INT32       Count;
    INT32       Capacity;
} FONT_CATALOG;

VOID FontCatalogLoad(FONT_CATALOG *Catalog);
VOID FontCatalogDestroy(FONT_CATALOG *Catalog);
