/*
 * Console commands to inspect and test entities.
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

void EntityDebug_Init( void );	// registers the commands and cvars
void EntityDebug_Reset( void );	// the map was changed
void EntityDebug_Frame( void );	// feeds the entity icons of the client
