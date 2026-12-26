/*
weapon_template_entities.h - weapons that are described by templates/weapons.json, as entities
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#pragma once

class CBaseEntity;
struct entvars_s;

void WeaponTemplates_Init( void );			// registers the command "dump_weapon_templates"
void WeaponTemplates_LoadForMap( void );	// before the weapons are precached
// nullptr if the weapon keeps its own code
CBaseEntity *CreateTemplateWeapon( const char *className, struct entvars_s *pev );
