/*
inventory_hud.h - display of the things that the player carries
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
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
