/***
*
*	Copyright (c) 1996-2001, Valve LLC. All rights reserved.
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

// The entity of a weapon that is described by a template: replaces the class of the weapon, see CreateEntityByName.

#pragma once
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "weapons/template_weapon.h"

class CTemplateWeapon : public CBasePlayerWeapon
{
	DECLARE_CLASS( CTemplateWeapon, CBasePlayerWeapon );
public:
	CTemplateWeapon( weapon_template_ptr source, const weapon_place_t &place );

	void Spawn() override;
	void Precache() override;
	void UpdateOnRemove() override;
	int AddToPlayer( CBasePlayer *pPlayer ) override;
	void ItemPostFrameAlways() override;
	void Drop() override;
	void Kill() override;

	CTemplateWeaponContext *Context() const { return static_cast<CTemplateWeaponContext *>( m_pWeaponContext.get( )); }
	const weapon_template_t &Template() const { return Context()->Template(); }

	// called by the context
	void PlaySound( const weapon_sound_t &sound );
	// Returns true if a blow has hit something. direction: of the first bullet
	bool PerformAttack( const weapon_fire_t &fire, const Vector &origin, const matrix3x3 &camera, const Vector &spread, const Vector &direction, int phase, bool chained, bool last, int swing );
	void StartCharge( const weapon_fire_t &fire );
	void EndCharge();
	void StopLoops();
	void FadeForZoom();
	void SuspendSpot( float time );
	bool HasActiveRockets();
	void Deployed();
	void Holstered( bool retire );

	void EXPORT SwingAgain();
	void EXPORT Smack();

	DECLARE_DATADESC();

private:
	void FireBullets( const weapon_fire_t &fire, const Vector &origin, const matrix3x3 &camera, const Vector &spread, const Vector &direction );
	void Launch( const weapon_fire_t &fire, const Vector &direction, int phase );
	bool Hit( const weapon_fire_t &fire, float damageFactor, int swing );
	void Shake( const weapon_shake_t &shake );
	void UpdateSpot();
	void RemoveSpot();
	void Recharge();
	void Suppress( int abilities );

	// not saved: the player holds the weapon anew after loading
	EHANDLE	m_hSpot;
	TraceResult m_trHit = {};
	const weapon_fire_t *m_lastFire = nullptr;
	const weapon_sound_t *m_loop = nullptr;
	std::string m_loopWave;
	float	m_flChargeStart = 0.0f;
	float	m_flPumpAt = 0.0f;
	float	m_flRechargeAt = 0.0f;
	const weapon_sound_t *m_pumpSound = nullptr;
};
