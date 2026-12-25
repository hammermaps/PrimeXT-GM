/*
player_inventory.h - limits and looks of inventory items, from templates/inventory.json
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once
#include "inventory_set.h"

void Inventory_Init( void );	// registers the command "dump_inventory"
void Inventory_Load( void );	// for every map, after the entity templates

extern CInventorySet g_inventorySet;
