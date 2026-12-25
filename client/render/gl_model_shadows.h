/*
gl_model_shadows.h - shadows of moving objects in the light of the map
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#ifndef GL_MODEL_SHADOWS_H
#define GL_MODEL_SHADOWS_H

// renders the objects from the direction of their main light, before the scene
void R_UpdateModelShadows( void );
// darkens the world, between the light of the map and the dynamic lights
void R_DrawModelShadows( void );
void R_InitModelShadows( void );	// shader, call it after the video mode has changed too
void R_FreeModelShadows( void );

#endif // GL_MODEL_SHADOWS_H
