/*
gl_blast.h - flash, shock wave and smoke of explosions
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once
#include "vector.h"

void Blast_Clear( void );
// scale: the one of the explosion sprite
void Blast_Start( const Vector &origin, float scale );
// adds the quads of all running explosions to the transparent list of the view
void Blast_AddToDrawList( void );
