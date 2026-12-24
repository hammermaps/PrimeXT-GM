/*
gl_foliage.h - trees and bushes
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once
#include "vector.h"
#include <vector>

class CDynLight;
class CFrustum;

// Studio models that stand in large numbers on the map: env_foliage entities and
// models that are scattered over a texture (foliage_profiles.h). All plants with
// the same model and level of detail are drawn together, far ones as a flat image.
// triangles of the first frame of a studio model, without fences and leaves
bool R_StudioModelTriangles( const char *name, int body, std::vector<Vector> &triangles );

void R_FoliageInit( void );
void R_FoliageShutdown( void );
void R_FoliageNewMap( void );		// places the plants before the next frame
void R_FoliageUpdateLight( void );	// the light of the map looks different now
void R_FoliageSetupFrame( float fov_x );
void R_RenderFoliage( void );
void R_RenderShadowFoliage( void );
void R_DrawLightForFoliage( CDynLight *pl );
void R_FoliageCasterBounds( const CFrustum &frustum, bool nocull, std::vector<Vector> &bounds );	// pairs of mins and maxs
