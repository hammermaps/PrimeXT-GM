/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   This source code contains proprietary and confidential information of
*   Valve LLC and its suppliers.  Access to this code is restricted to
*   persons who have executed a written SDK license with Valve.  Any access,
*   use or distribution of this code by or to any unlicensed person is illegal.
*
****/
//=========================================================
// Zombies of guards and soldiers
//=========================================================
#include "zombie.h"
#include "skill_values.h"

class CZombieBarney : public CZombie
{
	DECLARE_CLASS( CZombieBarney, CZombie );
public:
	const char *DefaultModel( void ) override { return "models/zombie_barney.mdl"; }
	float DefaultHealth( void ) override { return GetSkillValue( "zombie_barney_health" ); }
	float OneSlashDamage( void ) override { return GetSkillValue( "zombie_barney_dmg_one_slash" ); }
	float BothSlashDamage( void ) override { return GetSkillValue( "zombie_barney_dmg_both_slash" ); }
};

class CZombieSoldier : public CZombie
{
	DECLARE_CLASS( CZombieSoldier, CZombie );
public:
	const char *DefaultModel( void ) override { return "models/zombie_soldier.mdl"; }
	float DefaultHealth( void ) override { return GetSkillValue( "zombie_soldier_health" ); }
	float OneSlashDamage( void ) override { return GetSkillValue( "zombie_soldier_dmg_one_slash" ); }
	float BothSlashDamage( void ) override { return GetSkillValue( "zombie_soldier_dmg_both_slash" ); }
};

LINK_ENTITY_TO_CLASS( monster_zombie_barney, CZombieBarney );
LINK_ENTITY_TO_CLASS( monster_zombie_soldier, CZombieSoldier );
