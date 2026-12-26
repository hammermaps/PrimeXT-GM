/*
player_inventory.h - limits and looks of inventory items, from templates/inventory.json
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#pragma once
#include "inventory_set.h"

void Inventory_Init( void );	// registers the command "dump_inventory"
void Inventory_Load( void );	// for every map, after the entity templates

extern CInventorySet g_inventorySet;
