/*
inventory_set.h - limits and looks of the items in the inventory of the player, from templates/inventory.json
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK

The format of the file is that of halflife-featureful.
*/

#pragma once
#include <map>
#include <string>
#include <string_view>
#include "config_file.h"

#define MAX_INVENTORY_ITEMS	16	// different items that a player can have at once

struct inventory_item_t
{
	int		maxCount = 0;	// 0: no limit
	std::string	pickupTemplate;	// name of an entity template for item_pickup
};

class CInventorySet
{
public:
	void Clear();
	// returns false if nothing of the file can be used
	bool Read( std::string_view text, std::string_view fileName, config::ErrorList &errors );
	const inventory_item_t *Find( std::string_view name ) const;
	// "item_antidote", "item_radiation" or "item_adrenaline", 0: no limit
	int SpecialLimit( std::string_view className ) const;
	const std::map<std::string, inventory_item_t, std::less<>> &Items() const { return m_items; }
	// Templates that are written in the file itself, as text of a file with templates.
	const std::string &OwnTemplates() const { return m_ownTemplates; }

private:
	std::map<std::string, inventory_item_t, std::less<>>	m_items;
	std::map<std::string, int, std::less<>>	m_specialLimits;
	std::string	m_ownTemplates;
};
