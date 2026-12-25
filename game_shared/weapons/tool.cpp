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


// The tools: camera, radio, blowtorch and a plain one. Ported from halflife-featureful.

#include "tool.h"
#include "weaponinfo.h"
#include "const.h"

#ifndef CLIENT_DLL
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "user_messages.h"
#include "trigger_usetool.h"
#endif

static const tool_params_t g_tools[] =
{
	{ "weapon_camera", WEAPON_CAMERA, 5, "models/v_camera.mdl", "models/w_camera.mdl", "models/p_camera.mdl", "trip",
		"icon_camera", 2, 1, 3, { 0, 0 }, { 1.0f, 1.0f }, 1.0f, 1.82f, 0.73f, 1.8f, false },
	{ "weapon_radio", WEAPON_RADIO, 6, "models/v_radio.mdl", "models/w_radio.mdl", "models/p_radio.mdl", "hive",
		"icon_radio", 1, 3, 2, { 0, 0 }, { 1.0f, 1.0f }, 1.0f, 2.75f, 1.3f, 0.0f, false },
	{ "weapon_blowtorch", WEAPON_BLOWTORCH, 7, "models/v_btorch.mdl", "models/w_btorch.mdl", "models/p_btorch.mdl", "mp5",
		"icon_blowtorch", 2, 1, -1, { 0, 0 }, { 1.0f, 1.0f }, 1.0f, 0.1f, 0.5f, 0.0f, true },
	{ "weapon_tool", WEAPON_TOOL, 8, "models/v_satchel_radio.mdl", "models/w_radio.mdl", "models/p_radio.mdl", "hive",
		"icon_radio", 2, 3, 4, { 0, 1 }, { 2.7f, 3.7f }, 0.63f, 1.0f, 0.5f, 0.0f, false },
};

const tool_params_t *ToolParams( int weaponId )
{
	for( const tool_params_t &params : g_tools )
	{
		if( params.id == weaponId )
			return &params;
	}
	return nullptr;
}

CToolWeaponContext::CToolWeaponContext( std::unique_ptr<IWeaponLayer> &&layer, const tool_params_t &params ) :
	CBaseWeaponContext( std::move( layer )),
	m_params( params )
{
	m_iId = params.id;
	m_iClip = -1;
}

int CToolWeaponContext::GetItemInfo( ItemInfo *p ) const
{
	p->pszName = m_params.name;
	p->pszAmmo1 = NULL;
	p->iMaxAmmo1 = -1;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = WEAPON_NOCLIP;
	p->iFlags = 0;
	p->iSlot = 4;
	p->iPosition = m_params.position;
	p->iId = m_iId;
	p->iWeight = -1;
	return 1;
}

bool CToolWeaponContext::Deploy()
{
	m_iWaiting = 0;
	if( !DefaultDeploy( const_cast<char *>( m_params.viewModel ), const_cast<char *>( m_params.playerModel ),
		m_params.drawAnim, const_cast<char *>( m_params.animExt )))
		return false;
	m_flNextPrimaryAttack = GetNextPrimaryAttackDelay( m_params.deployTime );
	m_flTimeWeaponIdle = m_pLayer->GetWeaponTimeBase( UsePredicting( )) + m_params.deployTime;
	return true;
}

void CToolWeaponContext::Holster()
{
	m_iWaiting = 0;
#ifndef CLIENT_DLL
	Freeze( false );
	ShowIcon( false );
	StopBurning();
#endif
	m_pLayer->SetPlayerNextAttackTime( m_pLayer->GetWeaponTimeBase( UsePredicting( )) + m_params.holsterTime );
	if( m_params.holsterAnim >= 0 )
		SendWeaponAnim( m_params.holsterAnim );
}

#ifndef CLIENT_DLL
// the zone for this tool the player stands in and looks at its target, if it names one
CBaseEntity *CToolWeaponContext::FindZone()
{
	return FindUseToolZone( m_pLayer->GetWeaponEntity()->m_pPlayer, m_params.name );
}

// the client predicts no animations of these weapons, so they go past the prediction
void CToolWeaponContext::Animate( int anim )
{
	CBasePlayer *player = m_pLayer->GetWeaponEntity()->m_pPlayer;
	player->pev->weaponanim = anim;
	MESSAGE_BEGIN( MSG_ONE, SVC_WEAPONANIM, NULL, player->pev );
		WRITE_BYTE( anim );
		WRITE_BYTE( 0 );
	MESSAGE_END();
}

void CToolWeaponContext::Freeze( bool frozen )
{
	if( frozen == m_frozen )
		return;
	m_frozen = frozen;
	// 0 is the usual speed, so a frozen player keeps one unit
	g_engfuncs.pfnSetClientMaxspeed( m_pLayer->GetWeaponEntity()->m_pPlayer->edict(), frozen ? 1.0f : 0.0f );
}

void CToolWeaponContext::ShowIcon( bool show )
{
	if( show == m_icon )
		return;
	m_icon = show;
	CBasePlayer *player = m_pLayer->GetWeaponEntity()->m_pPlayer;
	MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, player->pev );
		WRITE_BYTE( show );
		WRITE_STRING( m_params.icon );
		if( show )
		{
			WRITE_BYTE( 0 );
			WRITE_BYTE( 255 );
			WRITE_BYTE( 0 );
		}
	MESSAGE_END();
}

void CToolWeaponContext::Burn()
{
	CBasePlayer *player = m_pLayer->GetWeaponEntity()->m_pPlayer;
	if( !m_burning )
	{
		m_burning = true;
		Animate( m_params.useAnim );
		player->EmitSoundScript( "Blowtorch.Fire" );
	}

	if( m_flBurnDamageTime > gpGlobals->time && m_flBurnDamageTime < gpGlobals->time + 1.0f )
		return;
	m_flBurnDamageTime = gpGlobals->time + 0.1f;

	UTIL_MakeVectors( player->pev->v_angle );
	const Vector start = player->GetGunPosition();
	TraceResult tr;
	UTIL_TraceLine( start, start + gpGlobals->v_forward * 64.0f, dont_ignore_monsters, player->edict(), &tr );
	if( tr.fAllSolid || tr.flFraction >= 1.0f )
		return;

	UTIL_Sparks( tr.vecEndPos );
	CBaseEntity *entity = CBaseEntity::Instance( tr.pHit );
	if( entity && entity->pev->takedamage )
	{
		ClearMultiDamage();
		entity->TraceAttack( player->pev, 1.0f, gpGlobals->v_forward, &tr, DMG_BURN );
		ApplyMultiDamage( player->pev, player->pev );
	}
}

void CToolWeaponContext::StopBurning()
{
	if( !m_burning )
		return;
	m_burning = false;
	STOP_SOUND( m_pLayer->GetWeaponEntity()->m_pPlayer->edict(), CHAN_WEAPON, "weapons/blowtorch-1.wav" );
}
#endif

void CToolWeaponContext::PrimaryAttack()
{
#ifndef CLIENT_DLL
	const float now = m_pLayer->GetWeaponTimeBase( UsePredicting( ));
	if( !FindZone( ))
	{
		StopBurning();
		ClientPrint( m_pLayer->GetWeaponEntity()->m_pPlayer->pev, HUD_PRINTCENTER, "This cannot be used here" );
		m_flNextPrimaryAttack = GetNextPrimaryAttackDelay( 1.0f );
		return;
	}

	if( m_params.burns )
	{
		Burn();
		if( !m_iWaiting )
		{
			// the zone reacts once a second
			m_iWaiting = 1;
			m_flUseTime = 1.0f;
		}
	}
	else
	{
		Animate( m_params.useAnim );
		m_iWaiting = 1;
		m_flUseTime = m_params.delay;
		m_flBusyTime = m_params.cycle;
		Freeze( true );
	}
	m_flNextPrimaryAttack = GetNextPrimaryAttackDelay( m_params.cycle );
	m_flTimeWeaponIdle = now + m_params.cycle + 0.1f;
#endif
}

void CToolWeaponContext::ItemPostFrame()
{
#ifndef CLIENT_DLL
	CBaseEntity *zone = FindZone();
	ShowIcon( zone != NULL );
	if( m_iWaiting && m_flUseTime <= 0.0f )
	{
		m_iWaiting = 0;
		CBasePlayer *player = m_pLayer->GetWeaponEntity()->m_pPlayer;
		if( zone )
			zone->Use( player, player, USE_TOGGLE, 0.0f );
	}
	if( m_frozen && m_flBusyTime <= 0.0f )
		Freeze( false );
#endif
	CBaseWeaponContext::ItemPostFrame();
}

void CToolWeaponContext::WeaponIdle()
{
#ifndef CLIENT_DLL
	if( m_burning )
	{
		StopBurning();
		m_iWaiting = 0;
		Animate( m_params.idleAnim[0] );
	}
#endif
	if( m_flTimeWeaponIdle > m_pLayer->GetWeaponTimeBase( UsePredicting( )))
		return;

	const int index = m_pLayer->GetRandomFloat( m_pLayer->GetRandomSeed(), 0.0f, 1.0f ) < 0.5f ? 0 : 1;
	SendWeaponAnim( m_params.idleAnim[index] );
	m_flTimeWeaponIdle = m_pLayer->GetWeaponTimeBase( UsePredicting( )) + m_params.idleTime[index];
}

void CToolWeaponContext::ReadData( const weapon_data_s &data )
{
	m_iWaiting = data.iuser1;
	m_flUseTime = data.fuser1;
	m_flBusyTime = data.fuser2;
}

void CToolWeaponContext::WriteData( weapon_data_s &data ) const
{
	data.iuser1 = m_iWaiting;
	data.fuser1 = m_flUseTime;
	data.fuser2 = m_flBusyTime;
}

void CToolWeaponContext::UpdateTimers( float time )
{
	m_flUseTime = Q_max( m_flUseTime - time, -1.0f );
	m_flBusyTime = Q_max( m_flBusyTime - time, -1.0f );
}
