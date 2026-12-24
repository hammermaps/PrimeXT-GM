/*
gl_texture_stream.h - keeps only the needed mip levels of large textures in video memory
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/
#pragma once

#include "brush_material.h"
#include "vector.h"

// The texture handle stays the same, only the size of the image behind it changes.
// Must be called right after the texture was loaded, does nothing without a budget.
void TexStream_Add( TextureHandle texture );
void TexStream_Free( void );

// once per frame, before the draw lists are built
void TexStream_Frame( void );
// The material is drawn in the current view. The density is the length of the
// texture coordinates that a surface has per unit.
void TexStream_Use( const mbrushmaterial_t &material, float density, const Vector &absmin, const Vector &absmax );
void TexStream_Info_f( void );
