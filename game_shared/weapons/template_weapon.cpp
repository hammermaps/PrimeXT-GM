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

#include "template_weapon.h"
#include "weaponinfo.h"
#include <algorithm>
#include <cmath>

#ifdef CLIENT_DLL
#include "const.h"
#include "hud.h"
#include "utils.h"
#else
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "weapons/weapon_template.h"
#define ENTITY() static_cast<CTemplateWeapon *>( m_pLayer->GetWeaponEntity( ))
#endif

static const float SHOTS_FORGET_DELAY = 0.4f;
static const float SHOTS_FORGET_TIME = 0.0225f;		// for each shot
static const float MAX_SINCE_SHOT = 100.0f;
static const int ENDLESS_RESERVE = 999;			// clip without a type of ammo

CTemplateWeaponContext::CTemplateWeaponContext( std::unique_ptr<IWeaponLayer> &&layer, weapon_template_ptr source, const weapon_place_t &place ) :
	CBaseWeaponContext( std::move( layer )),
	m_flags( 0 ),
	m_template( std::move( source )),
	m_place( place ),
	m_shots( 0 ),
	m_burst( 0 ),
	m_burstAlt( false ),
	m_swing( 0 ),
	m_phase( 0 ),
	m_flAction( 0.0f ),
	m_flSinceShot( MAX_SINCE_SHOT ),
	m_flInaccuracy( 0.0f )
{
	m_iId = place.id;
	m_iClip = !UsesClip() ? -1 : m_template->ammo.empty() ? m_template->maxClip : 0;
	m_usEvent = m_pLayer->PrecacheEvent( "events/template_weapon.sc" );
	Set( ALT_MODE, m_template->startInAltMode );
	Set( LASER, m_template->laserStartOn );

	if( !m_template->ammo.empty( ))
	{
		const weapon_range_t &amount = m_template->ammoAmount;
		m_iDefaultAmmo = amount.max > 0.0f ? (int)m_pLayer->GetRandomFloat( place.id, amount.min, amount.max + 0.99f ) :
			UsesClip() ? m_template->maxClip : m_template->exhaustible ? 5 : 0;
		if( m_template->recharge[0].interval > 0.0f && amount.max <= 0.0f )
			m_iDefaultAmmo = WeaponTemplates_MaxCarry( m_template->ammo );
	}
}

int CTemplateWeaponContext::GetItemInfo( ItemInfo *p ) const
{
	const weapon_template_t &t = *m_template;
	p->pszName = m_place.name;
	p->pszAmmo1 = t.ammo.empty() ? NULL : WeaponTemplates_Keep( t.ammo );
	p->iMaxAmmo1 = t.ammo.empty() ? -1 : WeaponTemplates_MaxCarry( t.ammo );
	p->pszAmmo2 = t.ammo2.empty() ? NULL : WeaponTemplates_Keep( t.ammo2 );
	p->iMaxAmmo2 = t.ammo2.empty() ? -1 : WeaponTemplates_MaxCarry( t.ammo2 );
	p->iMaxClip = UsesClip() ? t.maxClip : WEAPON_NOCLIP;
	p->iFlags = 0;
	if( t.exhaustible )
		p->iFlags |= ITEM_FLAG_LIMITINWORLD | ITEM_FLAG_EXHAUSTIBLE;
	if( t.recharge[0].interval > 0.0f )
		p->iFlags |= ITEM_FLAG_NOAUTOSWITCHEMPTY | ITEM_FLAG_NOAUTORELOAD;
	p->iSlot = m_place.slot;
	p->iPosition = m_place.position;
	p->iId = m_iId;
	p->iWeight = t.priority;
	return 1;
}

int CTemplateWeaponContext::Reserve()
{
	if( m_template->ammo.empty( ))
		return UsesClip() ? ENDLESS_RESERVE : 0;
	return m_pLayer->GetPlayerAmmo( m_iPrimaryAmmoType );
}

bool CTemplateWeaponContext::HasAmmo( const weapon_fire_t &fire )
{
	const int needed = std::max( fire.ammoPerFire, 1 );
	if( fire.secondaryAmmo )
		return m_template->ammo2.empty() || m_pLayer->GetPlayerAmmo( m_iSecondaryAmmoType ) >= needed;
	if(( m_template->ammo.empty() && !UsesClip( )) || fire.ammoPerFire <= 0 )
		return true;
	return ( UsesClip() ? m_iClip : Reserve( )) >= needed;
}

bool CTemplateWeaponContext::HasAnyAmmo()
{
	return m_template->ammo.empty() || m_iClip > 0 || Reserve() > 0 || ( !m_template->ammo2.empty() && m_pLayer->GetPlayerAmmo( m_iSecondaryAmmoType ) > 0 );
}

void CTemplateWeaponContext::TakeAmmo( const weapon_fire_t &fire )
{
	if( fire.ammoPerFire <= 0 )
		return;
	if( fire.secondaryAmmo )
	{
		if( !m_template->ammo2.empty( ))
			m_pLayer->SetPlayerAmmo( m_iSecondaryAmmoType, m_pLayer->GetPlayerAmmo( m_iSecondaryAmmoType ) - fire.ammoPerFire );
	}
	else if( UsesClip( ))
		m_iClip -= fire.ammoPerFire;
	else if( !m_template->ammo.empty( ))
		m_pLayer->SetPlayerAmmo( m_iPrimaryAmmoType, Reserve() - fire.ammoPerFire );
}

int CTemplateWeaponContext::ViewModelBody()
{
	if( !m_template->ammoToBody.empty( ))
	{
		const auto entry = m_template->ammoToBody.find( UsesClip() ? m_iClip : Reserve( ));
		return entry != m_template->ammoToBody.end() ? entry->second : 0;
	}
	return m_template->viewBody[InAltMode()];
}

void CTemplateWeaponContext::Animate( int anim )
{
	if( anim < 0 )
		return;
	m_pLayer->SetWeaponBodygroup( ViewModelBody( ));
	SendWeaponAnim( anim, ViewModelBody( ));
}

void CTemplateWeaponContext::AnimateAny( const weapon_anims_t &anims )
{
	if( !anims.empty( ))
		Animate( anims[m_pLayer->GetRandomInt( m_pLayer->GetRandomSeed(), 0, (int)anims.size() - 1 )] );
}

float CTemplateWeaponContext::Random( const weapon_range_t &range, int seed )
{
	return range.min < range.max ? m_pLayer->GetRandomFloat( m_pLayer->GetRandomSeed() + seed, range.min, range.max ) : range.min;
}

void CTemplateWeaponContext::DelayAttacks( float delay )
{
	m_flNextPrimaryAttack = std::max( m_flNextPrimaryAttack, Now() + delay );
	m_flNextSecondaryAttack = std::max( m_flNextSecondaryAttack, Now() + delay );
}

void CTemplateWeaponContext::PlaySound( const weapon_sound_t &sound )
{
#ifndef CLIENT_DLL
	ENTITY()->PlaySound( sound );
#endif
}

void CTemplateWeaponContext::ItemPostFrame()
{
	if( m_fInReload && m_template->ammo.empty() && m_pLayer->GetPlayerNextAttackTime() <= m_pLayer->GetWeaponTimeBase( false ))
	{
		m_iClip = iMaxClip();	// there is no ammo that the base class could count
		m_fInReload = FALSE;
	}

	if( !m_pLayer->CheckPlayerButtonFlag( IN_ATTACK ))
		Set( HELD, false );
	if( !m_pLayer->CheckPlayerButtonFlag( IN_ATTACK2 ))
		Set( HELD_ALT, false );

	if( Has( SWITCHING ) && m_flAction <= 0.0f )
	{
		const weapon_mode_switch_t &change = m_template->modeSwitch[InAltMode()];
		Set( SWITCHING, false );
		SetMode( !InAltMode( ));
		if( change.endAnim >= 0 )
		{
			Animate( change.endAnim );
			m_flTimeWeaponIdle = Now() + change.endAnimDuration;
		}
#ifdef CLIENT_DLL
		else if( m_pLayer->ShouldRunFuncs( ))
			gEngfuncs.GetViewModel()->curstate.body = ViewModelBody();
#endif
	}

	if( m_burst > 0 )
	{
		if( m_flAction > 0.0f )
			return;
		m_burst--;
		m_flAction = m_template->fire[m_burstAlt].burstInterval;
		if( !Shoot( m_burstAlt ))
			m_burst = 0;
		return;
	}
	if( Has( CHARGING ))
	{
		Charge();
		return;
	}
	if( Has( RESUME_ZOOM ) && m_flNextPrimaryAttack <= Now() && !m_fInReload )
	{
		Set( RESUME_ZOOM, false );
		if( InAltMode() && HasAnyAmmo( ))
			m_pLayer->SetPlayerFOV( (float)m_template->zoomFov );
	}
#ifndef CLIENT_DLL
	if( m_flNextPrimaryAttack <= Now( ))
		ENTITY()->StopLoops();
#endif
	CBaseWeaponContext::ItemPostFrame();
}

void CTemplateWeaponContext::SecondaryAttack()
{
	if( m_template->secondary == weapon_template_t::SECONDARY_FIRE )
		Attack( true );
	else if( m_template->secondary == weapon_template_t::SECONDARY_MODE )
		SwitchMode();
}

void CTemplateWeaponContext::Empty( const weapon_fire_t &fire, float delay )
{
	if( fire.standardEmptySound )
		PlayEmptySound();
	else if( m_iPlayEmptySound )
	{
		PlaySound( fire.emptySound );
		m_iPlayEmptySound = 0;
	}
	DelayAttacks( delay );
}

void CTemplateWeaponContext::Attack( bool alt )
{
	const weapon_fire_t &fire = m_template->fire[alt];
	if( fire.type == weapon_fire_t::NONE || Has( SWITCHING ) || m_fInSpecialReload == RELOAD_CLOSING )
		return;
	const int held = alt && m_template->secondary == weapon_template_t::SECONDARY_FIRE ? HELD_ALT : HELD;
	if( fire.semiauto && Has( held ))
		return;

	const bool charge = fire.chargeEachFire || fire.chargeTime > 0.0f || !fire.chargeAnims.empty();
	if( !fire.allowUnderwater && m_pLayer->GetPlayerWaterlevel() == 3 && ( !charge || fire.chargeUnderwaterCheck ))
	{
		Empty( fire, fire.delayUnderwater );
		return;
	}
	if( !HasAmmo( fire ) && ( !charge || fire.chargeAmmoCheck ))
	{
		if( !fire.secondaryAmmo && UsesClip() && Reserve() > 0 && ( m_template->autoReload || m_fInSpecialReload ))
		{
			Reload();
			if( m_fInReload || m_fInSpecialReload )
				return;
		}
		Empty( fire, fire.delayAfterEmpty );
		return;
	}

	m_fInSpecialReload = RELOAD_NONE;	// an attack ends the loading of single rounds
	if( charge )
	{
		StartCharge( alt );
		return;
	}

	if( !Shoot( alt ))
		return;
	if( fire.semiauto )
		Set( held, true );
	if( fire.burst > 1 )
	{
		m_burst = fire.burst - 1;
		m_burstAlt = alt;
		m_flAction = fire.burstInterval;
	}
}

bool CTemplateWeaponContext::Matches( const weapon_condition_t &condition )
{
	return ( condition.inAir < 0 || ( condition.inAir != 0 ) != m_pLayer->IsPlayerOnGround( )) &&
		( condition.ducking < 0 || ( condition.ducking != 0 ) == m_pLayer->IsPlayerDucking( )) &&
		( condition.moving < 0.0f || m_pLayer->GetPlayerVelocity().Length2D() > condition.moving );
}

// Counts the shot and returns how far its bullets may go to the side.
Vector CTemplateWeaponContext::NextSpread( const weapon_fire_t &fire )
{
	const weapon_spread_t &spread = fire.spread;
	const float forget = m_flSinceShot - std::max( fire.cycle, SHOTS_FORGET_DELAY );
	if( forget > 0.0f )
		m_shots -= (int)std::min( forget / SHOTS_FORGET_TIME, (float)MAX_SHOTS );
	m_shots = std::max( m_shots, 0 );
	if( m_shots == 0 )
		m_flInaccuracy = spread.inaccuracy;
	const bool first = m_shots == 0 && m_flSinceShot >= MAX_SINCE_SHOT;
	m_shots = std::min( m_shots + 1, (int)MAX_SHOTS );
	m_flInaccuracy = spread.NextInaccuracy( m_flInaccuracy, m_shots, first ? -1.0f : m_flSinceShot );
	m_flSinceShot = 0.0f;

	if( spread.rules.empty( ))
		return g_vecZero;
	const weapon_spread_rule_t *rule = &spread.rules.back();
	for( const weapon_spread_rule_t &candidate : spread.rules )
	{
		if( Matches( candidate.condition ))
		{
			rule = &candidate;
			break;
		}
	}
	if( spread.type == weapon_spread_t::STATIC )
		return Vector( rule->x, rule->y, 0.0f );
	const float value = rule->x + rule->y * m_flInaccuracy;
	return Vector( value, value, 0.0f );
}

void CTemplateWeaponContext::Kick( const weapon_fire_t &fire )
{
	m_pLayer->AddPlayerPunchangle( Random( fire.punchPitch ), Random( fire.punchYaw, 1 ), 0.0f );

	for( const weapon_kick_t &kick : fire.kicks )
	{
		if( !Matches( kick.condition ))
			continue;

		const Vector old = m_pLayer->GetPlayerPunchangle();
		const float extra = m_shots > 1 ? (float)m_shots : 0.0f;
		float pitch, yaw;
		if( kick.verticalMax > 0.0f )
			pitch = std::max( old.x - kick.vertical - kick.verticalModifier * extra, -kick.verticalMax );
		else
			pitch = Random( { -kick.vertical, kick.vertical }, 2 );
		if( kick.lateralMax > 0.0f )
		{
			const bool left = (( m_shots / ( kick.lateralPersistence + 1 )) & 1 ) != 0;
			const float strength = kick.lateral + kick.lateralModifier * extra;
			yaw = std::clamp( old.y + ( left ? strength : -strength ), -kick.lateralMax, kick.lateralMax );
		}
		else
			yaw = Random( { -kick.lateral, kick.lateral }, 3 );
		m_pLayer->AddPlayerPunchangle( pitch - old.x, yaw - old.y, 0.0f );
		break;
	}
}

bool CTemplateWeaponContext::Shoot( bool alt )
{
	const weapon_fire_t &fire = m_template->fire[alt];
	if( !HasAmmo( fire ))
	{
		Empty( fire, fire.delayAfterEmpty );
		return false;
	}
	const bool chained = m_flNextPrimaryAttack > -0.999f;	// follows the attack before
	TakeAmmo( fire );
	const bool last = fire.secondaryAmmo ? false : UsesClip() ? m_iClip <= 0 : !m_template->ammo.empty() && Reserve() <= 0;
	const Vector spread = NextSpread( fire );

	const uint32_t seed = m_pLayer->GetRandomSeed() + m_burst * 7;
	const Vector origin = m_pLayer->GetGunPosition();
	matrix3x3 camera = m_pLayer->GetCameraOrientation();
	if( fire.autoaim > 0.0f )
		camera.SetForward( m_pLayer->GetAutoaimVector( fire.autoaim ));

	// the first bullet is the same for client and server
	const Vector direction(
		( m_pLayer->GetRandomFloat( seed + 1, -0.5f, 0.5f ) + m_pLayer->GetRandomFloat( seed + 2, -0.5f, 0.5f )) * spread.x,
		( m_pLayer->GetRandomFloat( seed + 3, -0.5f, 0.5f ) + m_pLayer->GetRandomFloat( seed + 4, -0.5f, 0.5f )) * spread.y, 0.0f );

	const weapon_anims_t *anims = &fire.Anims( last );
	if( fire.type == weapon_fire_t::PROJECTILE && fire.grenadePhysics != weapon_fire_t::GRENADE_NO )
	{
		float maximum;
		const float speed = GrenadeSpeed( fire, GrenadePitch( m_pLayer->GetViewAngles().x ), maximum );
		if( speed >= maximum && !fire.farthestThrowAnims.empty( ))
			anims = &fire.farthestThrowAnims;
		else if( speed >= maximum * 0.5f && !fire.farThrowAnims.empty( ))
			anims = &fire.farThrowAnims;
	}
	if( fire.type == weapon_fire_t::MELEE && !anims->empty( ))
		Animate(( *anims )[m_swing++ % anims->size()] );
	else
		AnimateAny( *anims );

	WeaponEventParams params = {};
	params.flags = WeaponEventFlags::NotHost;
	params.eventindex = m_usEvent;
	params.origin = origin;
	params.angles = camera.GetAngles();
	params.fparam1 = fire.bullets > 1 ? spread.x : direction.x;
	params.fparam2 = fire.bullets > 1 ? spread.y : direction.y;
	params.iparam1 = m_iId | ( alt ? TEMPLATE_EVENT_ALT : 0 ) | ( last ? TEMPLATE_EVENT_LAST : 0 );
	if( m_pLayer->ShouldRunFuncs( ))
		m_pLayer->PlaybackWeaponEvent( params );

	bool hit = false;
#ifndef CLIENT_DLL
	hit = ENTITY()->PerformAttack( fire, origin, camera, spread, direction, m_phase, chained, last, m_swing );
#endif
	if( !fire.firePhases.empty( ))
		m_phase = ( m_phase + 1 ) % std::min( (int)fire.firePhases.size(), (int)MAX_PHASES );

	if( hit || !fire.kickOnHitOnly )
		Kick( fire );
	if( fire.pushback != 0.0f )
	{
		const Vector old = m_pLayer->GetPlayerVelocity();
		Vector velocity = old - camera.GetForward() * fire.pushback;
		if( !fire.pushbackVertical )
			velocity.z = old.z;
		m_pLayer->SetPlayerVelocity( velocity );
	}

	float cycle = last && fire.cycleLast > 0.0f ? fire.cycleLast : fire.cycle;
	if( hit && !fire.chargeEachFire )
		cycle = fire.hitCycle > 0.0f ? fire.hitCycle : std::max( fire.cycle * 0.5f, fire.cycle - 0.25f );
	m_flNextPrimaryAttack = GetNextPrimaryAttackDelay( cycle );
	if( m_template->secondary == weapon_template_t::SECONDARY_FIRE )
		m_flNextSecondaryAttack = Now() + cycle;
	else if( fire.switchModeDelay > 0.0f )
		m_flNextSecondaryAttack = std::max( m_flNextSecondaryAttack, Now() + fire.switchModeDelay );
	m_flTimeWeaponIdle = Now() + Random( fire.IdleDelay( last ));

	if( m_template->zoomResetOnFire && IsZoomed( ))
	{
		m_pLayer->SetPlayerFOV( 0.0f );
		if( m_template->zoomResume )
			Set( RESUME_ZOOM, true );
		else
			Set( ALT_MODE, false );
	}
	return true;
}

void CTemplateWeaponContext::StartCharge( bool alt )
{
	const weapon_fire_t &fire = m_template->fire[alt];
	Set( CHARGING, true );
	Set( CHARGING_ALT, alt );
	Set( COOLDOWN, false );
	m_flAction = fire.chargeTime;
	AnimateAny( fire.chargeAnims );
	DelayAttacks( fire.chargeTime );
#ifndef CLIENT_DLL
	ENTITY()->StartCharge( fire );
#endif
}

void CTemplateWeaponContext::Charge()
{
	const bool alt = Has( CHARGING_ALT );
	const weapon_fire_t &fire = m_template->fire[alt];
	const bool held = m_pLayer->CheckPlayerButtonFlag( alt && m_template->secondary == weapon_template_t::SECONDARY_FIRE ? IN_ATTACK2 : IN_ATTACK );

	if( fire.chargeEachFire )
	{
		// waits for the release of the button
		if( m_flAction > 0.0f || held )
			return;
		Set( CHARGING, false );
		Shoot( alt );
		Set( COOLDOWN, !fire.cooldownAnims.empty( ));
#ifndef CLIENT_DLL
		ENTITY()->EndCharge();
#endif
		return;
	}

	if( !held )
	{
		EndCharge();
		return;
	}
	if( m_flAction > 0.0f || m_flNextPrimaryAttack > Now( ))
		return;
	if( !fire.allowUnderwater && m_pLayer->GetPlayerWaterlevel() == 3 )
	{
		Empty( fire, fire.delayUnderwater );
		return;
	}
	if( !HasAmmo( fire ) && fire.chargeAmmoCheck )
	{
		EndCharge();
		return;
	}
	Shoot( alt );
}

void CTemplateWeaponContext::EndCharge()
{
	const weapon_fire_t &fire = m_template->fire[Has( CHARGING_ALT )];
	Set( CHARGING, false );
#ifndef CLIENT_DLL
	ENTITY()->EndCharge();
#endif
	AnimateAny( fire.cooldownAnims );
	PlaySound( fire.cooldownSound );
	DelayAttacks( fire.cooldownTime );
	m_flTimeWeaponIdle = Now() + fire.cooldownTime + 1.0f;
}

void CTemplateWeaponContext::Unzoom()
{
	Set( RESUME_ZOOM, false );
	if( m_template->zoomFov <= 0 )
		return;
	if( m_pLayer->GetPlayerFOV() != 0.0f )
		m_pLayer->SetPlayerFOV( 0.0f );
	Set( ALT_MODE, false );
}

void CTemplateWeaponContext::SwitchMode()
{
	if( Has( SWITCHING|HELD_ALT ) || m_fInSpecialReload == RELOAD_CLOSING )
		return;
	Set( HELD_ALT, true );		// once for every press of the button

	const weapon_mode_switch_t &change = m_template->modeSwitch[InAltMode()];
	DelayAttacks( change.attackDelay );
	m_fInSpecialReload = RELOAD_NONE;

	if( m_template->zoomFov > 0 && InAltMode() && m_template->zoomFov2 > 0 && m_pLayer->GetPlayerFOV() == (float)m_template->zoomFov )
	{
		m_pLayer->SetPlayerFOV( (float)m_template->zoomFov2 );
		PlaySound( m_template->zoomSound2 );
		return;
	}

	Animate( change.anim );
	if( change.anim >= 0 )
		m_flTimeWeaponIdle = Now() + std::max( change.attackDelay, change.bodyDelay ) + 0.1f;
	const float delay = std::max( change.bodyDelay, change.modeDelay );
	if( delay > 0.0f )
	{
		Set( SWITCHING, true );
		m_flAction = delay;
	}
	else
		SetMode( !InAltMode( ));
}

void CTemplateWeaponContext::SetMode( bool alt )
{
	const weapon_template_t &t = *m_template;
	Set( ALT_MODE, alt );
	m_shots = 0;
	if( t.zoomFov > 0 )
	{
		m_pLayer->SetPlayerFOV( alt ? (float)t.zoomFov : 0.0f );
		PlaySound( alt ? t.zoomSound : t.unzoomSound );
#ifndef CLIENT_DLL
		if( alt )
			ENTITY()->FadeForZoom();
#endif
	}
	if( t.toggleLaser )
	{
		Set( LASER, !Has( LASER ));
		PlaySound( Has( LASER ) ? t.laserOnSound : t.laserOffSound );
		m_flTimeWeaponIdle = 0.0f;
	}
}

// Returns false if there is nothing left to load.
bool CTemplateWeaponContext::StepManualReload()
{
	const bool alt = InAltMode(), empty = m_iClip <= 0;
	const weapon_reload_t &load = m_template->reload[alt][empty];
	const bool possible = m_iClip < iMaxClip() && Reserve() >= std::max( load.ammoCountMin, 1 );

	if( m_fInSpecialReload == RELOAD_NONE )
	{
		if( !possible )
			return false;
		Unzoom();
		const weapon_reload_part_t &start = m_template->startReload[alt][empty];
		Animate( start.anim );
		PlaySound( start.sound );
		m_fInSpecialReload = RELOAD_START;
		m_flTimeWeaponIdle = Now() + start.duration;
		DelayAttacks( std::max( start.duration, start.attackDelay ));
		return true;
	}
	if( m_flTimeWeaponIdle > Now( ))
		return true;

	if( m_fInSpecialReload == RELOAD_START )
	{
		if( !possible )
			return false;
		m_fInSpecialReload = RELOAD_LOAD;
		if( !load.anims.empty( ))
			Animate( load.anims[0].anim );
		PlaySound( load.sound );
		m_flTimeWeaponIdle = Now() + Random( load.idleDelay );
		return true;
	}

	// the round is in
	const int count = std::min( std::min( load.ammoCount, iMaxClip() - m_iClip ), Reserve( ));
	if( count > 0 )
	{
		m_iClip += count;
		if( !m_template->ammo.empty( ))
			m_pLayer->SetPlayerAmmo( m_iPrimaryAmmoType, Reserve() - count );
	}
	m_fInSpecialReload = RELOAD_START;
	return m_iClip < iMaxClip() && Reserve() >= std::max( load.ammoCountMin, 1 );
}

void CTemplateWeaponContext::Reload()
{
	if( !UsesClip() || m_fInReload || m_fInSpecialReload == RELOAD_CLOSING || Has( SWITCHING|CHARGING ))
		return;

	const bool alt = InAltMode(), empty = m_iClip <= 0;
	const weapon_reload_t &reload = m_template->reload[alt][empty];
	if( reload.waitForRecoil && m_fInSpecialReload == RELOAD_NONE && m_flNextPrimaryAttack > Now( ))
		return;

	if( m_iClip >= iMaxClip() || Reserve() <= 0 )
	{
		const weapon_reload_part_t &instead = m_template->reloadSubstitute[alt];
		if( m_fInSpecialReload == RELOAD_NONE && instead.anim >= 0 && m_flNextPrimaryAttack <= Now() && m_pLayer->CheckPlayerButtonFlag( IN_RELOAD ))
		{
			Animate( instead.anim );
			PlaySound( instead.sound );
			DelayAttacks( std::max( instead.attackDelay, 0.1f ));
			m_flTimeWeaponIdle = Now() + instead.idleDelay;
			return;
		}
		WeaponIdle();
		return;
	}

	if( m_template->manualReload )
	{
		if( !StepManualReload( ))
			WeaponIdle();
		return;
	}

	Unzoom();
	int anim = -1;
	if( !reload.anims.empty( ))
	{
		float random = m_pLayer->GetRandomFloat( m_pLayer->GetRandomSeed(), 0.0f, 1.0f );
		size_t index = 0;
		while( index + 1 < reload.anims.size() && random > reload.anims[index].chance )
			random -= reload.anims[index++].chance;
		anim = reload.anims[index].anim;
	}
	Animate( anim );
	PlaySound( reload.sound );
	m_fInReload = TRUE;
	m_pLayer->SetPlayerNextAttackTime( Now() + reload.duration );
	DelayAttacks( reload.attackDelay );
	m_flTimeWeaponIdle = Now() + Random( reload.idleDelay );
	if( m_template->endReload[alt][empty].anim >= 0 )
	{
		m_fInSpecialReload = RELOAD_CLOSING;
		m_flTimeWeaponIdle = Now() + reload.duration;
	}
#ifndef CLIENT_DLL
	if( reload.laserSuspend > 0.0f )
		ENTITY()->SuspendSpot( reload.laserSuspend );
#endif
}

void CTemplateWeaponContext::WeaponIdle()
{
	const bool alt = InAltMode(), empty = UsesClip() && m_iClip <= 0;
	ResetEmptySound();
	if( m_template->fire[alt].autoaim > 0.0f )
		m_pLayer->GetAutoaimVector( m_template->fire[alt].autoaim );

	if( m_flTimeWeaponIdle > Now() || Has( SWITCHING ))
		return;

	if( m_fInSpecialReload != RELOAD_NONE )
	{
		if( m_fInSpecialReload != RELOAD_CLOSING && StepManualReload( ))
			return;
		m_fInSpecialReload = RELOAD_NONE;
		const weapon_reload_part_t &end = m_template->endReload[alt][empty];
		Animate( end.anim );
		PlaySound( end.sound );
		DelayAttacks( end.attackDelay );
		m_flTimeWeaponIdle = Now() + end.idleDelay;
		return;
	}

	if( !HasAnyAmmo() && m_template->exhaustible )
	{
#ifndef CLIENT_DLL
		m_pLayer->GetWeaponEntity()->RetireWeapon();
#endif
		return;
	}
	if( Has( COOLDOWN ))
	{
		const weapon_fire_t &fire = m_template->fire[Has( CHARGING_ALT )];
		Set( COOLDOWN, false );
		AnimateAny( fire.cooldownAnims );
		PlaySound( fire.cooldownSound );
		m_flTimeWeaponIdle = Now() + fire.cooldownTime + 0.5f;
		return;
	}

	const std::vector<weapon_idle_t> &list = m_template->idle[alt][empty];
	if( list.empty( ))
		return;
	float random = m_pLayer->GetRandomFloat( m_pLayer->GetRandomSeed(), 0.0f, 1.0f );
	size_t index = 0;
	while( index + 1 < list.size() && random > list[index].chance )
		random -= list[index++].chance;
	Animate( list[index].anim );
	PlaySound( list[index].sound );
	m_flTimeWeaponIdle = Now() + std::max( Random( list[index].time, 1 ), 0.1f );
}

bool CTemplateWeaponContext::Deploy()
{
	const weapon_template_t &t = *m_template;
	const bool empty = UsesClip() && m_iClip <= 0;
	const weapon_deploy_t &deploy = t.deploy[InAltMode()][empty];

	m_flags &= SAVED_FLAGS;
	m_burst = m_shots = 0;
	m_flAction = 0.0f;
	m_flSinceShot = MAX_SINCE_SHOT;
	if( m_fInSpecialReload == RELOAD_CLOSING || !t.manualReload || ( !t.manualReloadContinue && !t.manualReloadRestart ))
		m_fInSpecialReload = RELOAD_NONE;
	else if( m_fInSpecialReload != RELOAD_NONE )
		m_fInSpecialReload = RELOAD_START;

	m_pLayer->SetWeaponBodygroup( ViewModelBody( ));
	if( !DefaultDeploy( const_cast<char *>( WeaponTemplates_Keep( t.viewModel )), const_cast<char *>( WeaponTemplates_Keep( t.playerModel )),
		std::max( deploy.anim, 0 ), const_cast<char *>( WeaponTemplates_Keep( t.animExt )), ViewModelBody( )))
		return false;
	PlaySound( deploy.sound );
	m_pLayer->SetPlayerNextAttackTime( Now() + deploy.duration );
	m_flTimeWeaponIdle = Now() + deploy.idleDelay;
#ifndef CLIENT_DLL
	ENTITY()->Deployed();
#endif
	return true;
}

bool CTemplateWeaponContext::CanHolster()
{
	if( Has( CHARGING ) && !m_template->fire[Has( CHARGING_ALT )].chargeHolster )
		return false;
#ifndef CLIENT_DLL
	if( Has( LASER ) && m_template->laserChecksRockets && ENTITY()->HasActiveRockets( ))
		return false;
#endif
	return true;
}

void CTemplateWeaponContext::Holster()
{
	const bool empty = UsesClip() && m_iClip <= 0;
	m_fInReload = FALSE;
	if( m_fInSpecialReload == RELOAD_CLOSING )
		m_fInSpecialReload = RELOAD_NONE;
	Unzoom();
	m_flags &= SAVED_FLAGS;
	m_burst = 0;
	m_pLayer->SetPlayerNextAttackTime( Now() + m_template->holster.attackDelay );
	m_flTimeWeaponIdle = Now() + 10.0f;
	Animate( empty ? m_template->holster.animEmpty : m_template->holster.anim );

	if( m_template->recharge[0].interval > 0.0f && !m_template->ammo.empty() && Reserve() <= 0 )
		m_pLayer->SetPlayerAmmo( m_iPrimaryAmmoType, 1 );	// an empty weapon cannot be selected
#ifndef CLIENT_DLL
	ENTITY()->Holstered( m_template->exhaustible && !HasAnyAmmo( ));
#endif
}

void CTemplateWeaponContext::ReadData( const weapon_data_s &data )
{
	m_flags = data.iuser1;
	m_shots = data.iuser2 & 15;
	m_burst = ( data.iuser2 >> 4 ) & 31;
	m_swing = data.iuser3 & 7;
	m_phase = ( data.iuser3 >> 3 ) & 31;
	m_burstAlt = ( data.iuser3 & 256 ) != 0;
	m_flAction = data.fuser1;
	m_flSinceShot = data.fuser2;
	m_flInaccuracy = data.fuser3;
}

void CTemplateWeaponContext::WriteData( weapon_data_s &data ) const
{
	// all of them have 10 bits with sign in delta.lst
	data.iuser1 = m_flags;
	data.iuser2 = m_shots | ( m_burst << 4 );
	data.iuser3 = ( m_swing & 7 ) | ( m_phase << 3 ) | ( m_burstAlt ? 256 : 0 );
	data.fuser1 = m_flAction;
	data.fuser2 = m_flSinceShot;
	data.fuser3 = m_flInaccuracy;
}

void CTemplateWeaponContext::UpdateTimers( float time )
{
	m_flAction = std::max( m_flAction - time, -1.0f );
	m_flSinceShot = std::min( m_flSinceShot + time, MAX_SINCE_SHOT );
}

float GrenadePitch( float pitch )
{
	return -10.0f + pitch * ( pitch < 0.0f ? 80.0f / 90.0f : 100.0f / 90.0f );
}

float GrenadeSpeed( const weapon_fire_t &fire, float pitch, float &maximum )
{
	const bool fast = fire.grenadePhysics == weapon_fire_t::GRENADE_ANNIVERSARY;
	maximum = fire.projectileSpeed > 0.0f ? fire.projectileSpeed : fast ? 1000.0f : 500.0f;
	return std::min(( 90.0f - pitch ) * ( fast ? 6.5f : 4.0f ), maximum );
}
