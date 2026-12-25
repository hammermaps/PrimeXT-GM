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
struct world_scene_surface_t;

void Pxwm_LoadWorld( model_t *mod );
void Pxwm_FreeWorld( void );
bool Pxwm_IsWorldLoaded( void );
void Pxwm_AddWorldDrawLists( void );
void Pxwm_InvalidateBindCache( void );
// colour and density of the liquid of a brush model, 0 is the world
const byte *Pxwm_LiquidColor( int submodel );
int Pxwm_CompareSolidEntries( const CSolidEntry *a, const CSolidEntry *b );
void Pxwm_DrawSolidEntry( CSolidEntry *entry );	// collects the surface, has to be finished with
void Pxwm_FlushSolidEntries( void );		// this before anything else is drawn
void Pxwm_DrawTransEntry( CTransEntry *entry );
void Pxwm_SetupSkyView( void );
struct world_scene_t *Pxwm_GetRenderScene( void );
// Cell of the current view and what may be seen of the boxes from there. Only the
// cell has to be asked for in each frame. 0 is outside of the cells, all is visible.
uint64_t Pxwm_CameraCell( void );
void Pxwm_CullBoxes( const Vector *mins, const Vector *maxs, size_t stride, size_t count, byte *visible );
msurface_t *Pxwm_AddPuddle( struct world_scene_surface_t *surface, const Vector &normal, const Vector &mins, const Vector &maxs );
void Pxwm_RemovePuddle( struct world_scene_surface_t *surface, msurface_t *puddle );
