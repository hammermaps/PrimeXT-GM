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
***/

#include "player_entity.h"
#include "maprules.h"
#include "entities/item_suit.h"

#define MAX_PLAYER_SETTINGS	48	// weapons and ammo

// Sets health, armor, equipment and ammo of the player. Numbers can have a prefix that says how they are used.
class CGamePlayerSettings : public CRulePointEntity
{
	DECLARE_CLASS( CGamePlayerSettings, CRulePointEntity );
public:
	bool PreKeyValue( const char *key, const char *value );
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	DECLARE_DATADESC();

private:
	enum { LOGON_LONG = 0, LOGON_SHORT, LOGON_NONE };
	enum { LIGHT_NONE = -1, LIGHT_NO_CHANGE = 0, LIGHT_FLASHLIGHT, LIGHT_NIGHT_VISION };
	enum { WEAPON_REMOVE = -1, WEAPON_GIVE = 1, WEAPON_GIVE_AGAIN = 2 };

	void ApplySuit( CBasePlayer *pPlayer );
	void ApplyWeapon( CBasePlayer *pPlayer, const char *name, int setting );

	string_t	m_iszHealth, m_iszMaxHealth, m_iszArmor, m_iszMaxArmor;
	string_t	m_iszAntidotes, m_iszRadcans, m_iszAdrenalines;
	int	m_iSuit, m_iSuitLogon, m_iSuitLight, m_iLongJump;
	int	m_iAllowOverheal, m_iAllowOvercharge;
	float	m_flArmorStrength;
	string_t	m_iszNames[MAX_PLAYER_SETTINGS];
	int	m_iValues[MAX_PLAYER_SETTINGS];
};

LINK_ENTITY_TO_CLASS( game_player_settings, CGamePlayerSettings );

BEGIN_DATADESC( CGamePlayerSettings )
	DEFINE_FIELD( m_iszHealth, FIELD_STRING ),
	DEFINE_FIELD( m_iszMaxHealth, FIELD_STRING ),
	DEFINE_FIELD( m_iszArmor, FIELD_STRING ),
	DEFINE_KEYFIELD( m_iszMaxArmor, FIELD_STRING, "max_armor" ),
	DEFINE_KEYFIELD( m_iszAntidotes, FIELD_STRING, "antidotes" ),
	DEFINE_KEYFIELD( m_iszRadcans, FIELD_STRING, "radcans" ),
	DEFINE_KEYFIELD( m_iszAdrenalines, FIELD_STRING, "adrenalines" ),
	DEFINE_KEYFIELD( m_iSuit, FIELD_INTEGER, "suit" ),
	DEFINE_KEYFIELD( m_iSuitLogon, FIELD_INTEGER, "suitlogon" ),
	DEFINE_KEYFIELD( m_iSuitLight, FIELD_INTEGER, "suitlight" ),
	DEFINE_KEYFIELD( m_iLongJump, FIELD_INTEGER, "longjump" ),
	DEFINE_KEYFIELD( m_iAllowOverheal, FIELD_INTEGER, "allow_overheal" ),
	DEFINE_KEYFIELD( m_iAllowOvercharge, FIELD_INTEGER, "allow_overcharge" ),
	DEFINE_KEYFIELD( m_flArmorStrength, FIELD_FLOAT, "armor_strength" ),
	DEFINE_AUTO_ARRAY( m_iszNames, FIELD_STRING ),
	DEFINE_AUTO_ARRAY( m_iValues, FIELD_INTEGER ),
END_DATADESC()

// "=5" set, "+5" add, "-5" subtract, "<5" at most, ">5" at least. A number alone sets the value unless it is 0.
// Returns false if nothing changes.
static bool ChangeValue( string_t setting, float &value )
{
	const char *text = STRING( setting );
	if( FStringNull( setting ) || !*text )
		return false;

	const float number = Q_atof( strchr( "=+-<>", *text ) ? text + 1 : text );
	const float oldValue = value;
	switch( *text )
	{
	case '=': value = number; return true;
	case '+': value += number; break;
	case '-': value -= number; break;
	case '<': value = Q_min( value, number ); break;
	case '>': value = Q_max( value, number ); break;
	default:
		if( number <= 0.0f )
			return false;
		value = number;
		return true;
	}
	return value != oldValue;
}

bool CGamePlayerSettings::PreKeyValue( const char *key, const char *value )
{
	// variables of the engine that would lose the prefix
	string_t *setting = FStrEq( key, "health" ) ? &m_iszHealth : FStrEq( key, "max_health" ) ? &m_iszMaxHealth
		: FStrEq( key, "armorvalue" ) ? &m_iszArmor : NULL;
	if( !setting )
		return false;
	*setting = ALLOC_STRING( value );
	return true;
}

void CGamePlayerSettings::KeyValue( KeyValueData *pkvd )
{
	if( ReadStringKey( pkvd, "max_armor", m_iszMaxArmor ) || ReadStringKey( pkvd, "antidotes", m_iszAntidotes )
		|| ReadStringKey( pkvd, "radcans", m_iszRadcans ) || ReadStringKey( pkvd, "adrenalines", m_iszAdrenalines )
		|| ReadKey( pkvd, "suit", m_iSuit ) || ReadKey( pkvd, "suitlogon", m_iSuitLogon ) || ReadKey( pkvd, "suitlight", m_iSuitLight )
		|| ReadKey( pkvd, "longjump", m_iLongJump ) || ReadKey( pkvd, "allow_overheal", m_iAllowOverheal )
		|| ReadKey( pkvd, "allow_overcharge", m_iAllowOvercharge ) || ReadKey( pkvd, "armor_strength", m_flArmorStrength ))
		return;

	BaseClass::KeyValue( pkvd );
	if( pkvd->fHandled )
		return;

	// ammo names that begin with a digit have a "_" in front of them
	const char *name = pkvd->szKeyName;
	const bool isWeapon = !Q_strnicmp( name, "weapon_", 7 );
	const char *ammo = *name == '_' ? name + 1 : !Q_stricmp( name, "Hand_Grenade" ) ? "Hand Grenade"
		: !Q_stricmp( name, "Satchel_Charge" ) ? "Satchel Charge" : !Q_stricmp( name, "Trip_Mine" ) ? "Trip Mine" : name;
	if( !isWeapon && CBasePlayer::GetAmmoIndex( ammo ) < 0 )
	{
		ALERT( at_aiconsole, "%s \"%s\": there is no key or ammo \"%s\"\n", GetClassname(), GetTargetname(), name );
		return;
	}
	for( int i = 0; i < MAX_PLAYER_SETTINGS; i++ )
	{
		if( !FStringNull( m_iszNames[i] ))
			continue;
		m_iszNames[i] = ALLOC_STRING( isWeapon ? name : ammo );
		m_iValues[i] = Q_atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
		return;
	}
	ALERT( at_warning, "%s \"%s\": at most %d weapons and kinds of ammo\n", GetClassname(), GetTargetname(), MAX_PLAYER_SETTINGS );
}

void CGamePlayerSettings::ApplySuit( CBasePlayer *pPlayer )
{
	const bool hasSuit = pPlayer->HasWeapon( WEAPON_SUIT );
	if( m_iSuit > 0 && !hasSuit )
	{
		if( m_iSuitLogon != LOGON_NONE )
			EMIT_SOUND_SUIT( pPlayer->edict(), m_iSuitLogon == LOGON_SHORT ? "!HEV_A0" : "!HEV_AAx" );
		pPlayer->AddWeapon( WEAPON_SUIT );
		pPlayer->m_bSuitLightRemoved = false;
	}
	else if( m_iSuit < 0 && hasSuit )
	{
		pPlayer->RemoveWeapon( WEAPON_SUIT );
		if( pPlayer->FlashlightIsOn() && !pPlayer->HasFlashlight( ))
			pPlayer->FlashlightTurnOff();
	}

	if( m_iLongJump > 0 && !pPlayer->m_fLongJump )
		pPlayer->GiveNamedItem( "item_longjump" );
	else if( m_iLongJump < 0 )
		pPlayer->SetLongJump( false );

	switch( m_iSuitLight )
	{
	case LIGHT_NONE:
		pPlayer->RemoveSuitLight();
		break;
	case LIGHT_FLASHLIGHT:
		pPlayer->m_bOwnFlashlight = true;
		pPlayer->m_bNightVision = false;
		break;
	case LIGHT_NIGHT_VISION:
		pPlayer->RemoveSuitLight();
		pPlayer->m_bNightVision = true;
		break;
	}
}

static void SelectAnyWeapon( CBasePlayer *pPlayer )
{
	for( CBasePlayerItem *pItem : pPlayer->m_rgpPlayerItems )
	{
		for( ; pItem; pItem = pItem->m_pNext )
		{
			if( pPlayer->SwitchWeapon( pItem ))
				return;
		}
	}
}

void CGamePlayerSettings::ApplyWeapon( CBasePlayer *pPlayer, const char *name, int setting )
{
	const bool hasWeapon = pPlayer->HasNamedPlayerItem( name );
	if( setting == WEAPON_GIVE_AGAIN || ( setting == WEAPON_GIVE && !hasWeapon ))
	{
		pPlayer->GiveNamedItem( name );
		return;
	}
	if( setting != WEAPON_REMOVE || !hasWeapon )
		return;

	for( CBasePlayerItem *pItem : pPlayer->m_rgpPlayerItems )
	{
		for( ; pItem; pItem = pItem->m_pNext )
		{
			if( !FClassnameIs( pItem->pev, name ))
				continue;
			const bool wasActive = pItem == pPlayer->m_pActiveItem;
			pPlayer->RemoveWeapon( pItem->iWeaponID() );
			pItem->DestroyItem();
			if( wasActive )
				SelectAnyWeapon( pPlayer );
			return;
		}
	}
}

void CGamePlayerSettings::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CBasePlayer *pPlayer = UTIL_TargetPlayer( pActivator );
	if( !pPlayer || !CanFireForActivator( pPlayer ))
		return;

	// the limits first, the values depend on them
	entvars_t *pevPlayer = pPlayer->pev;
	float number = pevPlayer->max_health;
	if( ChangeValue( m_iszMaxHealth, number ))
		pPlayer->SetMaxHealth( (int)number, !m_iAllowOverheal );
	number = pPlayer->MaxArmor();
	if( ChangeValue( m_iszMaxArmor, number ))
		pPlayer->SetMaxArmor( (int)number, !m_iAllowOvercharge );

	number = pevPlayer->health;
	if( ChangeValue( m_iszHealth, number ))
	{
		// what was above the maximum before stays
		const float limit = m_iAllowOverheal ? 9999.0f : Q_max( pevPlayer->max_health, pevPlayer->health );
		if( number < 1.0f )
			pPlayer->TakeDamage( pev, pev, pPlayer->GetDamageForHealth( pevPlayer->health, DMG_GENERIC ) + 5.0f, DMG_GENERIC );
		else
			pevPlayer->health = (int)Q_min( number, limit );
	}
	number = pevPlayer->armorvalue;
	if( ChangeValue( m_iszArmor, number ))
		pevPlayer->armorvalue = bound( 0.0f, number, m_iAllowOvercharge ? 9999.0f : Q_max( pPlayer->MaxArmor(), pevPlayer->armorvalue ));
	if( m_flArmorStrength > 0.0f )
		pPlayer->m_flArmorStrength = m_flArmorStrength;

	if( pPlayer->IsAlive( ))
	{
		ApplySuit( pPlayer );

		const struct
		{
			string_t	setting;
			int	&count;
		} canisters[] = { { m_iszAntidotes, pPlayer->m_rgItems[ITEM_ANTIDOTE] }, { m_iszRadcans, pPlayer->m_iRadcans }, { m_iszAdrenalines, pPlayer->m_iAdrenalines } };
		for( const auto &canister : canisters )
		{
			number = canister.count;
			if( ChangeValue( canister.setting, number ))
				canister.count = Q_max( (int)number, 0 );
		}

		// ammo first, otherwise a weapon without it would not be selected
		for( int pass = 0; pass < 2; pass++ )
		{
			for( int i = 0; i < MAX_PLAYER_SETTINGS && !FStringNull( m_iszNames[i] ); i++ )
			{
				const char *name = STRING( m_iszNames[i] );
				const int index = CBasePlayer::GetAmmoIndex( name );
				if( pass )
				{
					if( index < 0 )
						ApplyWeapon( pPlayer, name, m_iValues[i] );
				}
				else if( index >= 0 && m_iValues[i] > 0 )
				{
					char *ammo = const_cast<char *>( CBaseWeaponContext::AmmoInfoArray[index].pszName );
					pPlayer->GiveAmmo( m_iValues[i], ammo, MaxAmmoCarry( MAKE_STRING( ammo )));
				}
				else if( index >= 0 )
					pPlayer->m_rgAmmo[index] = Q_max( pPlayer->m_rgAmmo[index] + m_iValues[i], 0 );
			}
		}
	}

	if( !FStringNull( pev->target ))
		UTIL_FireTargets( GetTarget(), pPlayer, this, USE_TOGGLE, 0 );
}
