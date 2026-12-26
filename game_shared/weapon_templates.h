/*
weapon_templates.h - the weapon templates of the running game, loaded by client and server for every map
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#pragma once
#include <memory>
#include <string>
#include "item_info.h"
#include "weapon_template_set.h"

// place of a weapon in the display, the same with and without a template
struct weapon_place_t
{
	const char	*name;
	int			id;
	int			slot, position;
	bool		generic;	// has no code of its own
};

using weapon_template_ptr = std::shared_ptr<const weapon_template_t>;	// stays valid when the next map loads its files

// Returns the messages about mistakes in the files.
const config::ErrorList &WeaponTemplates_Load( bool multiplayer );
const CWeaponTemplates &WeaponTemplates_All( void );

// nullptr if the weapon has no template
weapon_template_ptr WeaponTemplates_Find( const char *weapon );
weapon_template_ptr WeaponTemplates_Find( int weaponId );
// the same, but only if the template replaces the code of the weapon
weapon_template_ptr WeaponTemplates_FindBehavior( const char *weapon );
weapon_template_ptr WeaponTemplates_FindBehavior( int weaponId );
bool WeaponTemplates_IsListed( const char *weapon );	// in the file, not only known by its built-in description

const weapon_place_t *WeaponTemplates_Place( const char *weapon );
const weapon_place_t *WeaponTemplates_Place( int weaponId );

// clip, ammo and priority of the template
void WeaponTemplates_ApplyTo( ItemInfo &info );
int WeaponTemplates_MaxCarry( const std::string &ammo );
// The same text at an address that stays valid.
const char *WeaponTemplates_Keep( const std::string &text );
