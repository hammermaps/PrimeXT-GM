/*
gl_pxwm.h - client renderer support for PXWM world maps
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/
#pragma once

#include "gl_common.h"

void Pxwm_LoadWorld( model_t *mod );
void Pxwm_FreeWorld( void );
void Pxwm_DrawWorld( void );
void Pxwm_SetupSkyView( void );
