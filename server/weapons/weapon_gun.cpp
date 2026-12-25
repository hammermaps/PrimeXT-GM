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

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "weapons/gun.h"
#include "weapons/minigun.h"
#include "server_weapon_layer_impl.h"

static const sound_script_default_t SOUND_LASER_ON = { "Eagle.LaserOn", CHAN_ITEM, { "weapons/desert_eagle_sight.wav" } };
static const sound_script_default_t SOUND_LASER_OFF = { "Eagle.LaserOff", CHAN_ITEM, { "weapons/desert_eagle_sight2.wav" } };
static const sound_script_default_t SOUND_ZOOM = { "SniperRifle.Zoom", CHAN_ITEM, { "weapons/sniper_zoom.wav" } };
static const sound_script_default_t SOUNDS_MINIGUN[] =
{
	{ "Minigun.SpinUp", CHAN_WEAPON, { "hassault/hw_spinup.wav" } },
	{ "Minigun.SpinDown", CHAN_WEAPON, { "hassault/hw_spindown.wav" } },
	{ "Minigun.Spin", CHAN_WEAPON, { "hassault/hw_spin.wav" } },
};

class CGunWeapon : public CBasePlayerWeapon
{
	DECLARE_CLASS( CGunWeapon, CBasePlayerWeapon );
public:
	explicit CGunWeapon( const gun_params_t &params ) : m_params( params )
	{
		m_pWeaponContext = std::make_unique<CGunWeaponContext>( std::make_unique<CServerWeaponLayerImpl>( this ), params );
	}

	// a gun with an own behavior brings its context
	CGunWeapon( const gun_params_t &params, std::unique_ptr<CGunWeaponContext> (*create)( CGunWeapon * )) : m_params( params )
	{
		m_pWeaponContext = create( this );
	}

	void Spawn() override
	{
		Precache();
		SET_MODEL( edict(), m_params.worldModel );
		FallInit();
	}

	void Precache() override;

	int AddToPlayer( CBasePlayer *pPlayer ) override
	{
		if( !BaseClass::AddToPlayer( pPlayer ))
			return FALSE;
		pPlayer->NotifyWeaponPickup( m_pWeaponContext->m_iId );
		return TRUE;
	}

	void ItemPostFrameAlways() override { Gun()->UpdateSpot(); }
	CGunWeaponContext *Gun() { return static_cast<CGunWeaponContext *>( m_pWeaponContext.get( )); }

	DECLARE_DATADESC();

private:
	const gun_params_t &m_params;
};

BEGIN_DATADESC( CGunWeapon )
	DEFINE_CUSTOM_FIELD( m_iLaserActive, FIELD_INTEGER, []( CBaseEntity *pEntity, void *pData, size_t dataSize )
	{
		memcpy( pData, &static_cast<CGunWeapon *>( pEntity )->Gun()->m_iLaserActive, dataSize );
	},
	[]( CBaseEntity *pEntity, const void *pData, size_t dataSize )
	{
		memcpy( &static_cast<CGunWeapon *>( pEntity )->Gun()->m_iLaserActive, pData, dataSize );
	}),
END_DATADESC()

void CGunWeapon::Precache()
{
	PRECACHE_MODEL( m_params.viewModel );
	PRECACHE_MODEL( m_params.worldModel );
	PRECACHE_MODEL( m_params.playerModel );
	PRECACHE_SOUND( m_params.fireSound );
	for( const char *shell : m_params.shells )
	{
		if( shell )
			PRECACHE_MODEL( shell );
	}

	switch( m_params.id )
	{
	case WEAPON_EAGLE:
		PRECACHE_SOUND( "weapons/desert_eagle_reload.wav" );
		PrecacheSoundScript( SOUND_LASER_ON );
		PrecacheSoundScript( SOUND_LASER_OFF );
		UTIL_PrecacheOther( "laser_spot" );
		break;
	case WEAPON_M249:
		PRECACHE_SOUND( "weapons/saw_reload.wav" );
		PRECACHE_SOUND( "weapons/saw_reload2.wav" );
		break;
	case WEAPON_SNIPERRIFLE:
		PRECACHE_SOUND( "weapons/sniper_bolt1.wav" );
		PRECACHE_SOUND( "weapons/sniper_bolt2.wav" );
		PRECACHE_SOUND( "weapons/sniper_reload_first_seq.wav" );
		PRECACHE_SOUND( "weapons/sniper_reload_second_seq.wav" );
		PRECACHE_SOUND( "weapons/sniper_reload3.wav" );
		PrecacheSoundScript( SOUND_ZOOM );
		break;
	case WEAPON_MINIGUN:
		for( const sound_script_default_t &sound : SOUNDS_MINIGUN )
			PrecacheSoundScript( sound );
		break;
	}
}

class CEagle : public CGunWeapon
{
public:
	CEagle() : CGunWeapon( g_eagleParams ) {}
};
LINK_ENTITY_TO_CLASS( weapon_eagle, CEagle );

class CM249 : public CGunWeapon
{
public:
	CM249() : CGunWeapon( g_m249Params ) {}
};
LINK_ENTITY_TO_CLASS( weapon_m249, CM249 );

class CSniperRifle : public CGunWeapon
{
public:
	CSniperRifle() : CGunWeapon( g_sniperParams ) {}
};
LINK_ENTITY_TO_CLASS( weapon_sniperrifle, CSniperRifle );

class CMinigun : public CGunWeapon
{
public:
	CMinigun() : CGunWeapon( g_minigunParams, []( CGunWeapon *weapon ) -> std::unique_ptr<CGunWeaponContext>
	{
		return std::make_unique<CMinigunWeaponContext>( std::make_unique<CServerWeaponLayerImpl>( weapon ));
	}) {}
};
LINK_ENTITY_TO_CLASS( weapon_minigun, CMinigun );
