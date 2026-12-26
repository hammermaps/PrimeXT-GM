/*
weapon_tool.cpp - the entities of the tools, see game_shared/weapons/tool.h
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "weapons/tool.h"
#include "server_weapon_layer_impl.h"

static const sound_script_default_t SOUND_BLOWTORCH = { "Blowtorch.Fire", CHAN_WEAPON, { "weapons/blowtorch-1.wav" } };

class CToolWeapon : public CBasePlayerWeapon
{
	DECLARE_CLASS( CToolWeapon, CBasePlayerWeapon );
public:
	explicit CToolWeapon( int id ) : m_params( *ToolParams( id ))
	{
		m_pWeaponContext = std::make_unique<CToolWeaponContext>( std::make_unique<CServerWeaponLayerImpl>( this ), m_params );
	}

	void Spawn() override
	{
		Precache();
		SET_MODEL( edict(), m_params.worldModel );
		FallInit();
	}

	void Precache() override
	{
		PRECACHE_MODEL( m_params.viewModel );
		PRECACHE_MODEL( m_params.worldModel );
		PRECACHE_MODEL( m_params.playerModel );
		if( m_params.burns )
			PrecacheSoundScript( SOUND_BLOWTORCH );
	}

	int AddToPlayer( CBasePlayer *pPlayer ) override
	{
		if( !BaseClass::AddToPlayer( pPlayer ))
			return FALSE;
		pPlayer->NotifyWeaponPickup( m_pWeaponContext->m_iId );
		return TRUE;
	}

private:
	const tool_params_t &m_params;
};

class CCameraTool : public CToolWeapon
{
public:
	CCameraTool() : CToolWeapon( WEAPON_CAMERA ) {}
};
LINK_ENTITY_TO_CLASS( weapon_camera, CCameraTool );

class CRadioTool : public CToolWeapon
{
public:
	CRadioTool() : CToolWeapon( WEAPON_RADIO ) {}
};
LINK_ENTITY_TO_CLASS( weapon_radio, CRadioTool );

class CBlowTorchTool : public CToolWeapon
{
public:
	CBlowTorchTool() : CToolWeapon( WEAPON_BLOWTORCH ) {}
};
LINK_ENTITY_TO_CLASS( weapon_blowtorch, CBlowTorchTool );

class CWeaponTool : public CToolWeapon
{
public:
	CWeaponTool() : CToolWeapon( WEAPON_TOOL ) {}
};
LINK_ENTITY_TO_CLASS( weapon_tool, CWeaponTool );
