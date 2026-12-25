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

// A weapon whose attacks, reload and animations come from a template (weapon_template_set.h).

#pragma once
#include "weapon_context.h"
#include "weapon_templates.h"

// iparam1 of the event: number of the weapon and these flags
enum
{
	TEMPLATE_EVENT_ALT	= 1 << 8,
	TEMPLATE_EVENT_LAST	= 1 << 9,	// the clip is empty now
};

class CTemplateWeaponContext : public CBaseWeaponContext
{
public:
	enum
	{
		ALT_MODE	= 1 << 0,
		LASER		= 1 << 1,
		SWITCHING	= 1 << 2,		// the mode changes when m_flAction has passed
		CHARGING	= 1 << 3,
		CHARGING_ALT	= 1 << 4,
		HELD		= 1 << 5,		// semi-automatic attack that has fired and waits for the release of the button
		HELD_ALT	= 1 << 6,
		COOLDOWN	= 1 << 7,		// animation after the attack
		RESUME_ZOOM	= 1 << 8,
		SAVED_FLAGS	= ALT_MODE | LASER,
	};

	CTemplateWeaponContext( std::unique_ptr<IWeaponLayer> &&layer, weapon_template_ptr source, const weapon_place_t &place );

	bool IsTemplate() const override { return true; }
	int GetItemInfo( ItemInfo *p ) const override;
	void ItemPostFrame() override;
	void PrimaryAttack() override { Attack( InAltMode( )); }
	void SecondaryAttack() override;
	void Reload() override;
	void WeaponIdle() override;
	bool Deploy() override;
	bool CanHolster() override;
	void Holster() override;
	int ViewModelBody() override;
	void ReadData( const weapon_data_s &data ) override;
	void WriteData( weapon_data_s &data ) const override;
	void UpdateTimers( float time ) override;

	const weapon_template_t &Template() const { return *m_template; }
	bool InAltMode() const { return ( m_flags & ALT_MODE ) != 0; }
	bool IsZoomed() { return m_template->zoomFov > 0 && m_pLayer->GetPlayerFOV() != 0.0f; }

	int		m_flags;

private:
	enum { RELOAD_NONE, RELOAD_START, RELOAD_LOAD, RELOAD_CLOSING };	// m_fInSpecialReload
	static constexpr int MAX_SHOTS = 15;
	static constexpr int MAX_PHASES = 32;

	float Now() { return m_pLayer->GetWeaponTimeBase( UsePredicting( )); }
	bool Has( int flag ) const { return ( m_flags & flag ) != 0; }
	void Set( int flag, bool on ) { m_flags = on ? m_flags | flag : m_flags & ~flag; }
	bool UsesClip() const { return m_template->maxClip > 0; }
	int Reserve();
	bool HasAmmo( const weapon_fire_t &fire );
	bool HasAnyAmmo();
	void TakeAmmo( const weapon_fire_t &fire );
	void Animate( int anim );
	void AnimateAny( const weapon_anims_t &anims );
	float Random( const weapon_range_t &range, int seed = 0 );
	void DelayAttacks( float delay );

	void Attack( bool alt );
	bool Shoot( bool alt );
	void Empty( const weapon_fire_t &fire, float delay );
	bool Matches( const weapon_condition_t &condition );
	Vector NextSpread( const weapon_fire_t &fire );
	void Kick( const weapon_fire_t &fire );
	void StartCharge( bool alt );
	void Charge();
	void EndCharge();
	void SwitchMode();
	void SetMode( bool alt );
	void Unzoom();
	bool StepManualReload();
	void PlaySound( const weapon_sound_t &sound );

	weapon_template_ptr m_template;
	const weapon_place_t &m_place;
	uint16_t m_usEvent;

	// goes through weapon_data_t, see ReadData
	int		m_shots;		// in a row, for the inaccuracy
	int		m_burst;		// shots that are left
	bool	m_burstAlt;
	int		m_swing;
	int		m_phase;
	float	m_flAction;		// time left until the charge is complete, the next shot of a burst or the change of the mode
	float	m_flSinceShot;
	float	m_flInaccuracy;
};

// Throws go higher than the view. pitch: result of the first function
float GrenadePitch( float pitch );
float GrenadeSpeed( const weapon_fire_t &fire, float pitch, float &maximum );
