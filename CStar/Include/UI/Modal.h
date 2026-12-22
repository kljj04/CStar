// CStar/Include/UI/Modal.h
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#pragma once

#include <Types.h>
#include <SDL3/SDL.h>

VOID    ModalOpen(VOID);
BOOLEAN ModalHandleEvent(CONST SDL_Event *Event);
VOID    ModalRender(VOID);
VOID    ModalDestroy(VOID);
