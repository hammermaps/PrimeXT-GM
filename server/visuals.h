/*
 * Looks of entities and effects by name, see game_shared/visual_set.h. The file templates/visuals.json can change them.
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * An entity calls PrecacheVisual( NAME ) in Precache and passes GetVisual( NAME ) to one of these functions.
 * All of them accept NULL and visuals without a model.
 */
#pragma once
#include "cbase.h"
#include "visual_set.h"

class CSprite;
class CBeam;

extern CVisualSet g_visuals;

void Visuals_Init( void );		// registers the command "dump_visuals"
void Visuals_Load( void );		// for every map, before the first entity
const config::ErrorList &Visuals_Errors( void );
void Visuals_PrecacheModel( const visual_t &visual );

float Visual_Pick( const visual_range_t &range );	// a random value of the range

// sets model, render mode and so on. Fields of "skip" (VISUAL_*) stay as they are.
void ApplyVisual( CBaseEntity *entity, const visual_t *visual, int skip = 0 );
CSprite *CreateSpriteFromVisual( const visual_t *visual, const Vector &origin );
CBeam *CreateBeamFromVisual( const visual_t *visual );

// effects that only exist on the client
void SendVisualSprite( const Vector &origin, const visual_t *visual );	// runs through its frames once or for "life" seconds
// a sprite that moves for "life" seconds and then fades out
void SendVisualRisingSprite( const Vector &origin, const visual_t *visual, const Vector &velocity, float fadeTime );
void SendVisualSpray( const Vector &origin, const Vector &direction, const visual_t *visual, int count, int speed, int noise );
void SendVisualLight( const Vector &origin, const visual_t *visual );
void SendVisualWave( const Vector &origin, float radius, const visual_t *visual );
// light on models only, at an entity (index + 0x10000 * attachment). A negative decay lets it grow.
void SendVisualElight( int entity, const Vector &origin, float radius, const visual_t *visual );
void SendVisualBeamToPoint( CBaseEntity *start, const Vector &end, const visual_t *visual, int attachment = 0 );
// beam between two entities (index + 0x10000 * attachment)
void SendVisualBeamEnts( int start, int end, const visual_t *visual );
// rising puff of smoke
void SendVisualSmoke( const Vector &origin, const visual_t *visual );
void SendVisualTrail( CBaseEntity *entity, int attachment, const visual_t *visual );	// beam that follows the entity
