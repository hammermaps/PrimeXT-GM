/*
weapon_templates.cpp - the weapon templates of the running game, loaded by client and server for every map
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include <cstring>
#include <set>
#include <vector>
#include "filesystem_utils.h"
#include "weapon_template_base.h"
#include "weapon_templates.h"

static const char TEMPLATES_FILE[] = "templates/weapons.json";

static const weapon_place_t g_places[] =
{
	{ "weapon_crowbar",		1, 0, 0, false },
	{ "weapon_9mmhandgun",	2, 1, 0, false },
	{ "weapon_357",			3, 1, 1, false },
	{ "weapon_9mmAR",		4, 2, 0, false },
	{ "weapon_crossbow",	6, 2, 2, false },
	{ "weapon_shotgun",		7, 2, 1, false },
	{ "weapon_rpg",			8, 3, 0, false },
	{ "weapon_gauss",		9, 3, 1, false },
	{ "weapon_egon",		10, 3, 2, false },
	{ "weapon_hornetgun",	11, 3, 3, false },
	{ "weapon_handgrenade",	12, 4, 0, false },
	{ "weapon_tripmine",	13, 4, 2, false },
	{ "weapon_satchel",		14, 4, 1, false },
	{ "weapon_snark",		15, 4, 3, false },
	{ "weapon_grapple",		16, 0, 3, false },
	{ "weapon_eagle",		17, 1, 2, false },
	{ "weapon_pipewrench",	18, 0, 1, false },
	{ "weapon_m249",		19, 2, 3, false },
	{ "weapon_displacer",	20, 3, 6, false },
	{ "weapon_shockrifle",	22, 3, 4, false },
	{ "weapon_sporelauncher", 23, 3, 5, false },
	{ "weapon_sniperrifle",	24, 2, 4, false },
	{ "weapon_knife",		25, 0, 2, false },
	{ "weapon_penguin",		26, 4, 4, false },
	{ "weapon_uzi",			27, 2, 5, true },
	{ "weapon_minigun",		28, 3, 7, false },
	{ "weapon_medkit",		29, 0, 4, false },
	{ "weapon_camera",		30, 4, 5, false },
	{ "weapon_radio",		31, 4, 6, false },
	{ "weapon_blowtorch",	32, 4, 7, false },
	{ "weapon_tool",		33, 4, 8, false },
	{ "weapon_melee",		48, 0, 5, true },
	{ "weapon_pistol",		50, 1, 4, true },
	{ "weapon_pistol2",		51, 1, 5, true },
	{ "weapon_smg",			52, 1, 6, true },
	{ "weapon_smg2",		53, 1, 7, true },
	{ "weapon_rifle",		54, 2, 6, true },
	{ "weapon_rifle2",		55, 2, 7, true },
	{ "weapon_shotgun2",	56, 2, 8, true },
	{ "weapon_sniperrifle2", 57, 2, 9, true },
	{ "weapon_throwable",	58, 4, 6, true },
};

static const struct { const char *name; int maximum; } g_ammo[] =
{
	{ "9mm", _9MM_MAX_CARRY },
	{ "357", _357_MAX_CARRY },
	{ "buckshot", BUCKSHOT_MAX_CARRY },
	{ "bolts", BOLT_MAX_CARRY },
	{ "rockets", ROCKET_MAX_CARRY },
	{ "uranium", URANIUM_MAX_CARRY },
	{ "ARgrenades", M203_GRENADE_MAX_CARRY },
	{ "Hand Grenade", HANDGRENADE_MAX_CARRY },
	{ "Satchel Charge", SATCHEL_MAX_CARRY },
	{ "Trip Mine", TRIPMINE_MAX_CARRY },
	{ "Snarks", SNARK_MAX_CARRY },
	{ "Hornets", HORNET_MAX_CARRY },
	{ "556", _556_MAX_CARRY },
	{ "762", _762_MAX_CARRY },
	{ "Shocks", SHOCK_MAX_CARRY },
	{ "spores", SPORE_MAX_CARRY },
	{ "Penguins", PENGUIN_MAX_CARRY },
	{ "Medicine", 100 },
};

static std::shared_ptr<const CWeaponTemplates> g_templates = std::make_shared<CWeaponTemplates>();
static std::set<std::string> g_listed;
static config::ErrorList g_errors;

static bool ReadFile( const std::string &name, std::string &text )
{
	std::vector<uint8_t> data;
	if( !fs::FileExists( name ) || !fs::LoadFileToBuffer( name, data ))
		return false;
	text.assign( data.begin(), data.end( ));
	return true;
}

const config::ErrorList &WeaponTemplates_Load( bool multiplayer )
{
	const auto templates = std::make_shared<CWeaponTemplates>();
	g_errors.Clear();
	g_listed.clear();

	std::string text;
	if( ReadFile( TEMPLATES_FILE, text ))
		templates->Read( text, TEMPLATES_FILE, multiplayer, ReadFile, WeaponTemplate_Base, g_errors );

	for( const auto &[name, entry] : templates->Templates( ))
	{
		const weapon_place_t *place = WeaponTemplates_Place( name.c_str( ));
		if( !place )
			g_errors.Add( TEMPLATES_FILE, 0, "there is no weapon \"" + name + "\"" );
		else if( entry.behavior && !entry.complete )
			g_errors.Add( TEMPLATES_FILE, 0, "\"" + name + "\": only models, ammo and priority of this weapon can be changed (or everything, with \"from_scratch\")" );
		else
			g_listed.insert( place->name );
	}
	for( const weapon_place_t &place : g_places )
	{
		if( place.generic && !templates->Find( place.name ))
			templates->AddBase( place.name, multiplayer, WeaponTemplate_Base, g_errors );
	}
	g_templates = templates;
	return g_errors;
}

const CWeaponTemplates &WeaponTemplates_All( void )
{
	return *g_templates;
}

weapon_template_ptr WeaponTemplates_Find( const char *weapon )
{
	return weapon_template_ptr( g_templates, g_templates->Find( weapon ));
}

weapon_template_ptr WeaponTemplates_Find( int weaponId )
{
	const weapon_place_t *place = WeaponTemplates_Place( weaponId );
	return place ? WeaponTemplates_Find( place->name ) : nullptr;
}

weapon_template_ptr WeaponTemplates_FindBehavior( const char *weapon )
{
	weapon_template_ptr result = WeaponTemplates_Find( weapon );
	if( !result || !result->complete || !WeaponTemplates_Place( weapon ))
		return nullptr;
	// The usual code cannot do without a clip or a type of ammo and always has its second attack.
	const bool needed = ( result->fields & ( weapon_template_t::FIELD_MAX_CLIP | weapon_template_t::FIELD_SECONDARY )) != 0 ||
		(( result->fields & weapon_template_t::FIELD_AMMO ) && result->ammo.empty( ));
	return result->behavior || needed || WeaponTemplates_Place( weapon )->generic ? result : nullptr;
}

weapon_template_ptr WeaponTemplates_FindBehavior( int weaponId )
{
	const weapon_place_t *place = WeaponTemplates_Place( weaponId );
	return place ? WeaponTemplates_FindBehavior( place->name ) : nullptr;
}

bool WeaponTemplates_IsListed( const char *weapon )
{
	return g_listed.count( weapon ) > 0;
}

const weapon_place_t *WeaponTemplates_Place( const char *weapon )
{
	const config::NoCase less;
	for( const weapon_place_t &place : g_places )
	{
		if( !less( place.name, weapon ) && !less( weapon, place.name ))
			return &place;
	}
	return nullptr;
}

const weapon_place_t *WeaponTemplates_Place( int weaponId )
{
	for( const weapon_place_t &place : g_places )
	{
		if( place.id == weaponId )
			return &place;
	}
	return nullptr;
}

const char *WeaponTemplates_Keep( const std::string &text )
{
	static std::set<std::string> texts;
	return texts.insert( text ).first->c_str();
}

int WeaponTemplates_MaxCarry( const std::string &ammo )
{
	for( const auto &entry : g_ammo )
	{
		if( ammo == entry.name )
			return entry.maximum;
	}
	return 100;		// a type that only the templates know
}

void WeaponTemplates_ApplyTo( ItemInfo &info )
{
	const weapon_template_ptr source = WeaponTemplates_Find( info.iId );
	if( !source )
		return;

	if( source->fields & weapon_template_t::FIELD_PRIORITY )
		info.iWeight = source->priority;
	if(( source->fields & weapon_template_t::FIELD_MAX_CLIP ) && info.iMaxClip != WEAPON_NOCLIP && source->maxClip > 0 )
		info.iMaxClip = source->maxClip;
	if(( source->fields & weapon_template_t::FIELD_AMMO ) && !source->ammo.empty() && info.pszAmmo1 )
	{
		info.pszAmmo1 = WeaponTemplates_Keep( source->ammo );
		info.iMaxAmmo1 = WeaponTemplates_MaxCarry( source->ammo );
	}
	if(( source->fields & weapon_template_t::FIELD_AMMO2 ) && !source->ammo2.empty() && info.pszAmmo2 )
	{
		info.pszAmmo2 = WeaponTemplates_Keep( source->ammo2 );
		info.iMaxAmmo2 = WeaponTemplates_MaxCarry( source->ammo2 );
	}
}
