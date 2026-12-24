/*
 * In-game icons, names and boxes of server entities (entity_show).
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

void EntityDebug_Init( void );
void EntityDebug_VidInit( void );
void EntityDebug_AddEntities( void );	// sprites and boxes, before the scene is drawn
void EntityDebug_DrawNames( void );	// 2D text, after the scene
