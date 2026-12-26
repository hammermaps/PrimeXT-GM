/*
weapon_template_entities.cpp - weapons that are described by templates/weapons.json, as entities
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "entity_templates.h"
#include "weapon_template_entities.h"
#include "weapons/weapon_template.h"

static const char *AttackName( const weapon_fire_t &fire )
{
	switch( fire.type )
	{
	case weapon_fire_t::BULLETS: return "bullets";
	case weapon_fire_t::MELEE: return "melee";
	case weapon_fire_t::PROJECTILE: return "projectile";
	default: return "none";
	}
}

static void Cmd_DumpWeaponTemplates_f( void )
{
	int count = 0;
	for( const auto &[name, entry] : WeaponTemplates_All().Templates( ))
	{
		if( !WeaponTemplates_IsListed( name.c_str( )))
			continue;
		count++;
		ALERT( at_console, "%s: %s, view \"%s\", clip %d, ammo \"%s\", \"%s\", attacks %s, %s\n", name.c_str(),
			WeaponTemplates_FindBehavior( name.c_str( )) ? "attacks of the template" : "own code",
			entry.viewModel.c_str(), entry.maxClip, entry.ammo.c_str(), entry.ammo2.c_str(), AttackName( entry.fire[0] ), AttackName( entry.fire[1] ));
		for( const std::string &key : entry.ignored )
			ALERT( at_console, "    without effect: %s\n", key.c_str( ));
	}
	ALERT( at_console, "dump_weapon_templates: %d templates\n", count );
}

void WeaponTemplates_Init( void )
{
	g_engfuncs.pfnAddServerCommand( "dump_weapon_templates", Cmd_DumpWeaponTemplates_f );
}

void WeaponTemplates_LoadForMap( void )
{
	for( const std::string &message : WeaponTemplates_Load( gpGlobals->maxClients > 1 ).Messages( ))
		ALERT( at_error, "%s\n", message.c_str( ));

	for( const auto &[name, entry] : WeaponTemplates_All().Templates( ))
	{
		for( const weapon_fire_t &fire : entry.fire )
		{
			if( !fire.projectileTemplateText.empty( ))
				EntityTemplates_Read( fire.projectileTemplateText, "templates/weapons.json" );
		}
	}
}

CBaseEntity *CreateTemplateWeapon( const char *className, entvars_t *pev )
{
	const weapon_template_ptr source = WeaponTemplates_FindBehavior( className );
	if( !source )
		return nullptr;

	if( !pev )
		pev = VARS( CREATE_ENTITY( ));
	// like GetClassPtr
	CTemplateWeapon *weapon = new CTemplateWeapon( source, *WeaponTemplates_Place( className ));
	weapon->pev = pev;
	pev->pContainingEntity->pvPrivateData = weapon;
	weapon->SetClassname( className );
	return weapon;
}
