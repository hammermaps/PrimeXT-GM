/*
inventory_hud.h - display of the things that the player carries
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once
#include <string>

struct inventory_look_t;

void InventoryHud_Init( void );
void InventoryHud_VidInit( void );
void InventoryHud_Reset( void );
void InventoryHud_Draw( void );
// for the journal: the icons in a row, returns the height
int InventoryHud_JournalHeight( void );
void InventoryHud_DrawJournal( int x, int y );
