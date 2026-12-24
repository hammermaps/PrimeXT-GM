/*
gl_pxwm_stream.h - keeps only the needed lightmap pages of PXWM worlds in video memory
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/
#pragma once

#include "texture_handle.h"
#include "vector.h"

struct pxwm_light_page_t;

// A page keeps its texture handle all the time, only the storage behind it
// changes. The pixels stay in memory, the lighting of models needs them anyway.
void Pxwm_StreamAddPage( TextureHandle texture, int light_page );
void Pxwm_StreamAddBounds( TextureHandle texture, const Vector &mins, const Vector &maxs );
void Pxwm_StreamFinishLoad( void );
void Pxwm_StreamFree( void );

// once per frame, before the draw lists are built
void Pxwm_StreamFrame( void );
// the texture is drawn in this frame: loads it at once if it is missing
void Pxwm_StreamUse( TextureHandle texture );
void Pxwm_StreamInfo_f( void );
