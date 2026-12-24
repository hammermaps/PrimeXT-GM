/*
gl_pxwm.h - client renderer support for PXWM world maps
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/
#pragma once

#include "gl_common.h"

class CSolidEntry;
class CTransEntry;
struct world_scene_t;

void Pxwm_LoadWorld( model_t *mod );
void Pxwm_FreeWorld( void );
bool Pxwm_IsWorldLoaded( void );
void Pxwm_AddWorldDrawLists( void );
void Pxwm_InvalidateBindCache( void );
void Pxwm_DrawSolidEntry( CSolidEntry *entry );
void Pxwm_DrawTransEntry( CTransEntry *entry );
void Pxwm_SetupSkyView( void );
struct world_scene_t *Pxwm_GetRenderScene( void );
