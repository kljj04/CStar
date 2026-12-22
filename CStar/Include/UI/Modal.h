// CStar/Include/UI/Modal.h
// CStar Project
// Copyright (C) 2026 CStar Developer kljj04

#pragma once

#include <Types.h>
#include <SDL3/SDL.h>

#define MODAL_PENDING   0
#define MODAL_CONFIRMED 1
#define MODAL_CANCELLED 2

BOOLEAN ModalOpen(CONST CHAR8 *Title, CONST CHAR8 *Message, CONST CHAR8 *Confirm);
BOOLEAN ModalIsOpen(VOID);
BOOLEAN ModalIsAnimating(VOID);
INT32   ModalAdvance(VOID);
VOID    ModalResize(FLOAT32 Width, FLOAT32 Height);
VOID    ModalHandleEvent(CONST SDL_Event *Event);
VOID    ModalRender(SDL_Renderer *Renderer);
VOID    ModalDestroy(VOID);
