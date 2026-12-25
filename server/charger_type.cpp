/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/
#include "charger_type.h"
#include "gamerules.h"
#include "skill.h"
#include "game_features.h"
#include "skill_values.h"

const charger_type_t g_healthCharger =
{
	{ "WallHealth.Deny", CHAN_ITEM, { "items/medshotno1.wav" } },
	{ "WallHealth.Start", CHAN_ITEM, { "items/medshot4.wav" } },
	{ "WallHealth.ChargingLoop", CHAN_STATIC, { "items/medcharge4.wav" } },
	{ "WallHealth.Recharge", CHAN_ITEM, { "items/medshot4.wav" } },
	"healthcharger_rate",
	[]() { return (int)gSkillData.healthchargerCapacity; },
	[]() { return g_pGameRules->FlHealthChargerRechargeTime(); },
	[]( CBasePlayer *player ) { return player->HasWeapon( WEAPON_SUIT ) || g_features.nosuit_allow_healthcharger; },
	[]( CBasePlayer *player ) { return player->pev->max_health - player->pev->health; },
	[]( CBasePlayer *player, float amount ) { player->TakeHealth( amount, DMG_GENERIC ); },
};

const charger_type_t g_suitCharger =
{
	{ "SuitRecharge.Deny", CHAN_ITEM, { "items/suitchargeno1.wav" }, PITCH_NORM, 0.85f },
	{ "SuitRecharge.Start", CHAN_ITEM, { "items/suitchargeok1.wav" }, PITCH_NORM, 0.85f },
	{ "SuitRecharge.ChargingLoop", CHAN_STATIC, { "items/suitcharge1.wav" }, PITCH_NORM, 0.85f },
	{ "SuitRecharge.Recharge", CHAN_ITEM, {} },
	"suitcharger_rate",
	[]() { return (int)gSkillData.suitchargerCapacity; },
	[]() { return g_pGameRules->FlHEVChargerRechargeTime(); },
	[]( CBasePlayer *player ) { return player->HasWeapon( WEAPON_SUIT ) != FALSE; },
	[]( CBasePlayer *player ) { return player->MaxArmor() - player->pev->armorvalue; },
	[]( CBasePlayer *player, float amount ) { player->TakeArmor( amount ); },
};

void charger_type_t::Precache( void ) const
{
	for( const sound_script_default_t *sound : { &deny, &start, &loop, &recharge } )
		CBaseEntity::PrecacheSoundScript( *sound );
}

int charger_type_t::Charge( CBasePlayer *player, int juice ) const
{
	const float missing = Missing( player );
	if( missing <= 0.0f || juice <= 0 )
		return 0;
	const int amount = Q_min( Q_min( Q_max( (int)SkillValue( rateSkill ), 1 ), juice ), (int)ceil( missing ));
	Give( player, amount );	// limits a fraction itself
	return amount;
}
