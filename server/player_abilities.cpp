/*
player_abilities.cpp - what the map can change about the player: abilities, speed, armor, lights, revival
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "gamerules.h"
#include "game_features.h"
#include "skill_values.h"
#include "user_messages.h"
#include "entity_sounds.h"

CBasePlayer *UTIL_TargetPlayer( CBaseEntity *pActivator, bool mustBeAlive )
{
	CBaseEntity *pPlayer = pActivator && pActivator->IsPlayer() ? pActivator : NULL;
	if( !pPlayer && !g_pGameRules->IsMultiplayer( ))
		pPlayer = UTIL_PlayerByIndex( 1 );
	return pPlayer && ( !mustBeAlive || pPlayer->IsAlive( )) ? (CBasePlayer *)pPlayer : NULL;
}

bool CBasePlayer::CanRevive( void ) const
{
	return m_iAdrenalines > 0 && !FBitSet( m_bitsLastDamage, DMG_FALL|DMG_DROWN );
}

void CBasePlayer::Revive( void )
{
	m_iAdrenalines--;
	m_flNextRevive = 0.0f;
	m_flAdrenalineEnd = gpGlobals->time + SkillValue( "adrenaline_duration" );
	m_iAdrenalineSaves = (int)SkillValue( "adrenaline_deathsaves" );
	EmitSoundScript( "Player.AdrenalineUse" );

	pev->deadflag = DEAD_NO;
	pev->health = bound( 1.0f, SkillValue( "adrenaline_health" ), pev->max_health );
	pev->movetype = MOVETYPE_WALK;
	pev->view_ofs = FBitSet( pev->flags, FL_DUCKING ) ? VEC_DUCK_VIEW : VEC_VIEW;
	if( m_pActiveItem )
		m_pActiveItem->Deploy();
	m_pClientActiveItem = NULL;	// the display was cleared
	m_fWeapon = FALSE;
}

void CBasePlayer::SetSuppressed( int abilities )
{
	m_iSuppressed = abilities;
	g_engfuncs.pfnSetPhysicsKeyValue( edict(), PLAYER_ABILITIES_KEY, va( "%d", m_iSuppressed | m_iSuppressedByWeapon ));
}

void CBasePlayer::SetSuppressedByWeapon( int abilities )
{
	if( m_iSuppressedByWeapon == abilities )
		return;
	m_iSuppressedByWeapon = abilities;
	SetSuppressed( m_iSuppressed );
}

float CBasePlayer::GetBaseSpeed( void ) const
{
	return CVAR_GET_FLOAT( "sv_maxspeed" );
}

float CBasePlayer::GetOverriddenSpeed( void ) const
{
	if( m_flSpeedOverride <= 0.0f )
		return GetBaseSpeed();
	return Q_max( m_bSpeedAbsolute ? m_flSpeedOverride : m_flSpeedOverride * GetBaseSpeed(), 1.0f );
}

float CBasePlayer::MaxArmor( void ) const
{
	return m_flMaxArmor > 0.0f ? m_flMaxArmor : BaseClass::MaxArmor();
}

float CBasePlayer::ArmorStrength( void ) const
{
	return m_flArmorStrength > 0.0f ? m_flArmorStrength : 2.0f;
}

void CBasePlayer::SetMaxArmor( float maxArmor, bool clampArmor )
{
	m_flMaxArmor = Q_max( maxArmor, 1.0f );
	if( clampArmor )
		pev->armorvalue = Q_min( pev->armorvalue, m_flMaxArmor );
}

void CBasePlayer::SetMaxHealth( float maxHealth, bool clampHealth )
{
	pev->max_health = Q_max( maxHealth, 1.0f );
	if( clampHealth )
		pev->health = Q_min( pev->health, pev->max_health );
}

void CBasePlayer::ReportArmor( void )
{
	// there are sentences for every 5 percent
	const int percent = (int)( pev->armorvalue * 100.0f / Q_max( MaxArmor(), 1.0f ) + 0.5f );
	char sentence[64];
	Q_snprintf( sentence, sizeof( sentence ), "!HEV_%1dP", bound( 0, percent / 5 - 1, 19 ));
	SetSuitUpdate( sentence, FALSE, SUIT_NEXT_IN_30SEC );
}

bool CBasePlayer::HasFlashlight( void ) const
{
	return m_bOwnFlashlight || ( HasWeapon( WEAPON_SUIT ) && !m_bSuitLightRemoved );
}

void CBasePlayer::RemoveSuitLight( void )
{
	if( FlashlightIsOn( ))
		FlashlightTurnOff();
	m_bOwnFlashlight = m_bNightVision = false;
	m_bSuitLightRemoved = true;
}

void CBasePlayer::UpdateFlicker( void )
{
	if( !m_bFlashlightOn || !m_bFlashlightFlicker || gpGlobals->time < m_flNextFlicker )
		return;
	pev->effects ^= EF_DIMLIGHT;
	m_flNextFlicker = gpGlobals->time + RANDOM_FLOAT( 0.1f, 0.5f );
}

void CBasePlayer::SetLongJump( bool enable )
{
	m_fLongJump = enable;
	g_engfuncs.pfnSetPhysicsKeyValue( edict(), "slj", enable ? "1" : "0" );
}

void CBasePlayer::NotifyPickup( const char *className )
{
	if( m_bHidePickups )
		return;
	MESSAGE_BEGIN( MSG_ONE, gmsgItemPickup, NULL, pev );
		WRITE_STRING( className );
	MESSAGE_END();
}

void CBasePlayer::NotifyWeaponPickup( int id )
{
	if( m_bHidePickups )
		return;
	MESSAGE_BEGIN( MSG_ONE, gmsgWeapPickup, NULL, pev );
		WRITE_BYTE( id );
	MESSAGE_END();
}
