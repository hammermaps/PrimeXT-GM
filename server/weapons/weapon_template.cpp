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

#include <algorithm>
#include <cmath>
#include "weapon_template.h"
#include "player.h"
#include "player_abilities.h"
#include "monsters.h"
#include "soundent.h"
#include "gamerules.h"
#include "projectiles.h"
#include "skill_values.h"
#include "entity_templates.h"
#include "server_weapon_layer_impl.h"
#include "user_messages.h"
#include "shake.h"

static const float RANGE_MODIFIER_DISTANCE = 500.0f;
static const int BODY_HIT_VOLUME = 128, WALL_HIT_VOLUME = 512;

BEGIN_DATADESC( CTemplateWeapon )
	DEFINE_FUNCTION( SwingAgain ),
	DEFINE_FUNCTION( Smack ),
	DEFINE_CUSTOM_FIELD( m_flags, FIELD_INTEGER, []( CBaseEntity *pEntity, void *pData, size_t dataSize )
	{
		const int flags = static_cast<CTemplateWeapon *>( pEntity )->Context()->m_flags & CTemplateWeaponContext::SAVED_FLAGS;
		memcpy( pData, &flags, dataSize );
	},
	[]( CBaseEntity *pEntity, const void *pData, size_t dataSize )
	{
		memcpy( &static_cast<CTemplateWeapon *>( pEntity )->Context()->m_flags, pData, dataSize );
	}),
END_DATADESC()

static float RandomValue( const weapon_range_t &range )
{
	return range.min < range.max ? RANDOM_FLOAT( range.min, range.max ) : range.min;
}

static float DamageValue( const weapon_damage_t &damage )
{
	if( damage.skill.empty( ))
		return RandomValue( damage.value );
	return SkillValue( damage.skill.c_str( ));
}

CTemplateWeapon::CTemplateWeapon( weapon_template_ptr source, const weapon_place_t &place )
{
	m_pWeaponContext = std::make_unique<CTemplateWeaponContext>( std::make_unique<CServerWeaponLayerImpl>( this ), std::move( source ), place );
}

void CTemplateWeapon::Spawn()
{
	if( Template().worldModel.empty() || Template().viewModel.empty( ))
	{
		ALERT( at_error, "%s: templates/weapons.json doesn't describe this weapon\n", GetClassname( ));
		UTIL_Remove( this );
		return;
	}
	Precache();
	const weapon_template_t &t = Template();
	SET_MODEL( edict(), WeaponTemplates_Keep( t.worldModel ));
	pev->sequence = t.worldSequence;
	if( t.worldAnimated )
	{
		pev->animtime = gpGlobals->time;
		pev->framerate = 1.0f;
	}
	FallInit();
}

void CTemplateWeapon::Precache()
{
	const weapon_template_t &t = Template();
	for( const std::string &model : { t.viewModel, t.worldModel, t.playerModel, t.fire[0].shellModel, t.fire[1].shellModel,
		t.fire[0].shellModelAlternating, t.fire[1].shellModelAlternating, t.fire[0].spraySprite, t.fire[1].spraySprite } )
	{
		if( !model.empty( ))
			PRECACHE_MODEL( WeaponTemplates_Keep( model ));
	}
	t.ForEachSound( []( const weapon_sound_t &sound )
	{
		for( const std::string &wave : sound.waves )
			PRECACHE_SOUND( WeaponTemplates_Keep( wave ));
	});
	for( const std::string &sound : t.modelSounds )
		PRECACHE_SOUND( WeaponTemplates_Keep( sound ));
	PRECACHE_SOUND( "weapons/357_cock1.wav" );

	for( const weapon_fire_t &fire : t.fire )
	{
		if( fire.type != weapon_fire_t::PROJECTILE || fire.projectile.empty( ))
			continue;
		CProjectileTemplateScope scope( fire.projectileTemplate );
		PrecacheProjectile( this, fire.projectile.c_str( ));
	}
	if( t.toggleLaser || t.laserStartOn )
		UTIL_PrecacheOther( "laser_spot" );
}

int CTemplateWeapon::AddToPlayer( CBasePlayer *pPlayer )
{
	if( !BaseClass::AddToPlayer( pPlayer ))
		return FALSE;
	pPlayer->NotifyWeaponPickup( m_pWeaponContext->m_iId );
	return TRUE;
}

void CTemplateWeapon::UpdateOnRemove()
{
	RemoveSpot();
	BaseClass::UpdateOnRemove();
}

void CTemplateWeapon::Drop()
{
	RemoveSpot();
	StopLoops();
	BaseClass::Drop();
}

void CTemplateWeapon::Kill()
{
	RemoveSpot();
	StopLoops();
	BaseClass::Kill();
}

void CTemplateWeapon::PlaySound( const weapon_sound_t &sound )
{
	if( sound.waves.empty() || !m_pPlayer )
		return;
	const std::string &wave = sound.waves[RANDOM_LONG( 0, (int)sound.waves.size() - 1 )];
	EMIT_SOUND_DYN( m_pPlayer->edict(), sound.channel, WeaponTemplates_Keep( wave ), RandomValue( sound.volume ), sound.attenuation, 0, (int)RandomValue( sound.pitch ));
	if( sound.looped )
	{
		m_loop = &sound;
		m_loopWave = wave;
	}
}

void CTemplateWeapon::StopLoops()
{
	if( !m_loop || !m_pPlayer )
		return;
	STOP_SOUND( m_pPlayer->edict(), m_loop->channel, m_loopWave.c_str( ));
	m_loop = nullptr;
}

void CTemplateWeapon::StartCharge( const weapon_fire_t &fire )
{
	m_flChargeStart = gpGlobals->time;
	PlaySound( fire.chargeSound );
	if( fire.preventMovement )
		Suppress( PLAYER_SUPPRESS_MOVEMENT );
}

void CTemplateWeapon::EndCharge()
{
	StopLoops();
	Suppress( 0 );
}

void CTemplateWeapon::Suppress( int abilities )
{
	if( Template().preventJump )
		SetBits( abilities, PLAYER_SUPPRESS_JUMP );
	m_pPlayer->SetSuppressedByWeapon( abilities );
}

void CTemplateWeapon::Deployed()
{
	const weapon_recharge_t &recharge = Template().recharge[0];
	if( recharge.onlyDeployed || m_flRechargeAt <= 0.0f )
		m_flRechargeAt = gpGlobals->time + recharge.interval;
	m_loop = nullptr;
	m_flPumpAt = 0.0f;
	Suppress( 0 );
}

void CTemplateWeapon::Holstered( bool retire )
{
	RemoveSpot();
	StopLoops();
	m_pPlayer->SetSuppressedByWeapon( 0 );
	SetThink( nullptr );
	if( retire )
	{
		m_pPlayer->RemoveWeapon( m_pWeaponContext->m_iId );
		SetThink( &CTemplateWeapon::DestroyItem );
		pev->nextthink = gpGlobals->time + 0.1f;
	}
}

void CTemplateWeapon::ItemPostFrameAlways()
{
	UpdateSpot();
	Recharge();
	if( m_flPumpAt > 0.0f && m_flPumpAt <= gpGlobals->time )
	{
		m_flPumpAt = 0.0f;
		PlaySound( *m_pumpSound );
	}
}

void CTemplateWeapon::Recharge()
{
	const weapon_recharge_t &recharge = Template().recharge[Context()->InAltMode()];
	if( recharge.interval <= 0.0f || Template().ammo.empty( ))
		return;
	int &ammo = m_pPlayer->m_rgAmmo[PrimaryAmmoIndex()];
	const int maximum = m_pPlayer->GetMaxAmmo( PrimaryAmmoIndex( ));
	if( ammo >= maximum )
	{
		m_flRechargeAt = gpGlobals->time + recharge.interval;
		return;
	}
	bool added = false;
	while( ammo < maximum && m_flRechargeAt <= gpGlobals->time )
	{
		ammo++;
		m_flRechargeAt += recharge.interval;
		added = true;
	}
	if( added )
		PlaySound( recharge.sound );
}

bool CTemplateWeapon::PerformAttack( const weapon_fire_t &fire, const Vector &origin, const matrix3x3 &camera, const Vector &spread, const Vector &direction, int phase, bool chained, bool last, int swing )
{
	CBasePlayer *player = m_pPlayer;
	bool hit = false;
	m_lastFire = &fire;

	switch( fire.type )
	{
	case weapon_fire_t::BULLETS:
		FireBullets( fire, origin, camera, spread, direction );
		break;
	case weapon_fire_t::PROJECTILE:
		Launch( fire, direction, phase );
		break;
	case weapon_fire_t::MELEE:
		hit = Hit( fire, chained && !g_pGameRules->IsMultiplayer() && !fire.chargeDamage ? fire.nextSwingFactor : 1.0f, swing );
		if( !hit && !fire.chargeEachFire )
		{
			SetThink( &CTemplateWeapon::SwingAgain );
			pev->nextthink = gpGlobals->time + 0.1f;
		}
		break;
	default:
		break;
	}

	if( fire.sound.looped && m_loop != &fire.sound )
		PlaySound( fire.sound );	// the others come with the event
	player->SetAnimation( PLAYER_ATTACK1 );
	if( fire.type != weapon_fire_t::MELEE || fire.volume )
		player->m_iWeaponVolume = fire.volume;
	player->m_iWeaponFlash = fire.flash;
	if( fire.muzzleflash )
		SetBits( player->pev->effects, EF_MUZZLEFLASH );
	if( fire.aiSound )
	{
		player->m_iExtraSoundTypes = fire.aiSound;
		player->m_flStopExtraSoundTime = gpGlobals->time + fire.aiSoundTime;
	}
	Shake( fire.shake );
	if( fire.laserSuspend > 0.0f )
		SuspendSpot( fire.laserSuspend );
	if( fire.pumpDelay > 0.0f && !( last && fire.hasIdleDelayEmpty ))
	{
		m_flPumpAt = gpGlobals->time + fire.pumpDelay;
		m_pumpSound = &fire.pumpSound;
	}
	m_flRechargeAt = gpGlobals->time + std::max( Template().recharge[0].interval, Template().recharge[0].delayAfterFire );

	if( last && !Template().ammo.empty() && !Template().exhaustible && player->m_rgAmmo[PrimaryAmmoIndex()] <= 0 )
		player->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );
	return hit;
}

void CTemplateWeapon::FireBullets( const weapon_fire_t &fire, const Vector &origin, const matrix3x3 &camera, const Vector &spread, const Vector &first )
{
	ClearMultiDamage();
	for( int i = 0; i < fire.bullets; i++ )
	{
		Vector side = first;
		if( i > 0 )
		{
			side.x = ( RANDOM_FLOAT( -0.5f, 0.5f ) + RANDOM_FLOAT( -0.5f, 0.5f )) * spread.x;
			side.y = ( RANDOM_FLOAT( -0.5f, 0.5f ) + RANDOM_FLOAT( -0.5f, 0.5f )) * spread.y;
		}
		const Vector direction = ( camera.GetForward() + camera.GetRight() * side.x + camera.GetUp() * side.y ).Normalize();
		const Vector end = origin + direction * fire.bulletDistance;

		TraceResult tr;
		SetBits( gpGlobals->trace_flags, FTRACE_MATERIAL_TRACE );
		UTIL_TraceLine( origin, end, dont_ignore_monsters, m_pPlayer->edict(), &tr );
		ClearBits( gpGlobals->trace_flags, FTRACE_MATERIAL_TRACE );

		if( tr.flFraction < 1.0f )
		{
			float damage = DamageValue( fire.damage );
			if( fire.rangeModifier != 1.0f )
				damage *= std::pow( fire.rangeModifier, ( tr.vecEndPos - origin ).Length() / RANGE_MODIFIER_DISTANCE );
			if( CBaseEntity *entity = CBaseEntity::Instance( tr.pHit ))
				entity->TraceAttack( m_pPlayer->pev, damage, direction, &tr, fire.damage.type ? fire.damage.type : DMG_BULLET );
			TEXTURETYPE_PlaySound( &tr, origin, end, BULLET_PLAYER_MP5 );
			DecalGunshot( &tr, BULLET_PLAYER_MP5, origin, end );
		}
		UTIL_BubbleTrail( origin, tr.vecEndPos, (int)( fire.bulletDistance * tr.flFraction / 64.0f ));
	}
	ApplyMultiDamage( m_pPlayer->pev, m_pPlayer->pev );
}

void CTemplateWeapon::Launch( const weapon_fire_t &fire, const Vector &side, int phase )
{
	const bool thrown = fire.grenadePhysics != weapon_fire_t::GRENADE_NO;
	Vector angles = m_pPlayer->pev->v_angle;
	if( fire.projectilePunch )
		angles = angles + m_pPlayer->pev->punchangle;
	if( thrown )
		angles.x = GrenadePitch( angles.x );

	Vector forward, right, up;
	UTIL_MakeVectorsPrivate( angles, forward, right, up );
	Vector head = m_pPlayer->GetGunPosition();
	Vector start = head + forward * fire.projectileOffset.forward + right * fire.projectileOffset.side + up * fire.projectileOffset.up;
	if( !fire.firePhases.empty( ))
	{
		const weapon_offset_t &offset = fire.firePhases[phase % fire.firePhases.size()];
		start += up * offset.up + right * offset.side;
		head += up * offset.up + right * offset.side;
	}

	projectile_launch_t launch;
	launch.name = fire.projectile.c_str();
	launch.owner = m_pPlayer;
	launch.origin = start;
	launch.direction = forward;
	launch.speed = fire.projectileSpeed;

	if( thrown )
	{
		float maximum;
		Vector velocity = forward * GrenadeSpeed( fire, angles.x, maximum );
		if( fire.projectileAdd != weapon_fire_t::ADD_NOTHING )
			velocity += m_pPlayer->GetAbsVelocity();
		launch.speed = std::max( velocity.Length(), 1.0f );
		launch.direction = velocity.Normalize();
	}
	else if( fire.projectileToCross )
	{
		TraceResult tr;
		UTIL_TraceLine( head, head + forward * 4096.0f, dont_ignore_monsters, m_pPlayer->edict(), &tr );
		launch.direction = ( tr.vecEndPos - start ).Normalize();
	}
	launch.direction = ( launch.direction + right * side.x + up * side.y ).Normalize();
	launch.angles = UTIL_VecToAngles( launch.direction );

	if( fire.projectileTime >= 0.0f )
	{
		launch.time = fire.projectileTime;
		if( fire.projectileCooked && fire.chargeEachFire )
			launch.time -= gpGlobals->time - m_flChargeStart;
		launch.time = std::max( std::max( launch.time, fire.projectileTimeMin ), 0.01f );	// 0 is the usual time
	}
	launch.damage = fire.damage.IsSet() ? DamageValue( fire.damage ) : 0.0f;

	CProjectileTemplateScope scope( fire.projectileTemplate );
	CBaseEntity *projectile = LaunchProjectile( launch );
	if( !projectile || thrown )
		return;
	const Vector velocity = m_pPlayer->GetAbsVelocity();
	if( fire.projectileAdd == weapon_fire_t::ADD_ABSOLUTE )
		projectile->SetAbsVelocity( projectile->GetAbsVelocity() + velocity );
	else if( fire.projectileAdd == weapon_fire_t::ADD_PROJECTION )
		projectile->SetAbsVelocity( projectile->GetAbsVelocity() + launch.direction * DotProduct( velocity, launch.direction ));
}

bool CTemplateWeapon::Hit( const weapon_fire_t &fire, float damageFactor, int swing )
{
	CBasePlayer *player = m_pPlayer;
	UTIL_MakeVectors( player->pev->v_angle );
	const Vector forward = gpGlobals->v_forward;
	const Vector start = player->GetGunPosition();
	Vector end = start + forward * fire.meleeDistance;

	TraceResult tr;
	UTIL_TraceLine( start, end, dont_ignore_monsters, player->edict(), &tr );
	if( tr.flFraction >= 1.0f )
	{
		UTIL_TraceHull( start, end, dont_ignore_monsters, head_hull, player->edict(), &tr );
		if( tr.flFraction >= 1.0f )
			return false;

		CBaseEntity *touched = CBaseEntity::Instance( tr.pHit );
		if( !touched || touched->IsBSPModel( ))
			FindHullIntersection( start, tr, VEC_DUCK_HULL_MIN, VEC_DUCK_HULL_MAX, player->edict( ));
		end = tr.vecEndPos;	// the point on the surface, the hull may have ended in front of it
	}

	if( !fire.hitAnims.empty( ))
		m_pWeaponContext->SendWeaponAnim( fire.hitAnims[swing % fire.hitAnims.size()], m_pWeaponContext->ViewModelBody( ));
	player->SetAnimation( PLAYER_ATTACK1 );
	Shake( fire.hitShake );

	CBaseEntity *entity = CBaseEntity::Instance( tr.pHit );
	if( !entity )
		return true;

	float damage = DamageValue( fire.damage ) * damageFactor;
	if( fire.chargeDamage )
	{
		const float perSecond = fire.damageChargedFactor.IsSet() ? DamageValue( fire.damageChargedFactor ) : damage;
		const float maximum = fire.damageChargedMax.IsSet() ? DamageValue( fire.damageChargedMax ) : damage * 2.0f;
		damage = std::min( damage + ( gpGlobals->time - m_flChargeStart ) * perSecond, maximum );
	}
	ClearMultiDamage();
	entity->TraceAttack( player->pev, damage, forward, &tr, fire.damage.type ? fire.damage.type : DMG_CLUB );
	ApplyMultiDamage( player->pev, player->pev );

	if( entity->Classify() != CLASS_NONE && entity->Classify() != CLASS_MACHINE )
	{
		PlaySound( fire.hitBodySound );
		player->m_iWeaponVolume = BODY_HIT_VOLUME;
		return true;
	}

	const float volume = TEXTURETYPE_PlaySound( &tr, start, start + ( end - start ) * 2.0f, BULLET_PLAYER_CROWBAR );
	weapon_sound_t sound = fire.hitWallSound;
	if( !g_pGameRules->IsMultiplayer( ))	// there are no sounds of materials in multiplayer
	{
		sound.volume.min *= volume;
		sound.volume.max *= volume;
	}
	PlaySound( sound );
	player->m_iWeaponVolume = WALL_HIT_VOLUME;
	if( fire.hitDecal )
	{
		m_trHit = tr;
		SetThink( &CTemplateWeapon::Smack );
		pev->nextthink = gpGlobals->time + fire.smackDelay;
	}
	return true;
}

void CTemplateWeapon::SwingAgain()
{
	if( !m_pPlayer || !m_lastFire || m_pPlayer->m_pActiveItem != this || !Hit( *m_lastFire, 1.0f, 0 ))
		return;
	const float cycle = m_lastFire->hitCycle > 0.0f ? m_lastFire->hitCycle : std::max( m_lastFire->cycle * 0.5f, m_lastFire->cycle - 0.25f );
	m_pWeaponContext->m_flNextPrimaryAttack = m_pWeaponContext->m_flNextSecondaryAttack = cycle;
}

void CTemplateWeapon::Smack()
{
	if( !m_pPlayer || !m_lastFire || !UTIL_IsValidEntity( m_trHit.pHit ))
		return;
	UTIL_MakeVectors( m_pPlayer->pev->v_angle );
	const Vector start = m_pPlayer->GetGunPosition();
	DecalGunshot( &m_trHit, BULLET_PLAYER_CROWBAR, start, start + gpGlobals->v_forward * m_lastFire->meleeDistance );
}

void CTemplateWeapon::Shake( const weapon_shake_t &shake )
{
	if( shake.amplitude <= 0.0f || shake.duration <= 0.0f || !FBitSet( m_pPlayer->pev->flags, FL_ONGROUND ))
		return;
	UTIL_ScreenShakePlayer( m_pPlayer, shake.amplitude, shake.frequency, shake.duration );
}

void CTemplateWeapon::FadeForZoom()
{
	const weapon_template_t &t = Template();
	if( t.zoomFade > 0.0f || t.zoomFadeHold > 0.0f )
		UTIL_ScreenFade( m_pPlayer, Vector( t.zoomFadeColor[0], t.zoomFadeColor[1], t.zoomFadeColor[2] ), t.zoomFade, t.zoomFadeHold, t.zoomFadeAlpha, FFADE_IN );
}

bool CTemplateWeapon::HasActiveRockets()
{
	CBaseEntity *rocket = nullptr;
	while(( rocket = UTIL_FindEntityByClassname( rocket, "rpg_rocket" )) != nullptr )
	{
		if( rocket->pev->owner == m_pPlayer->edict() && !FBitSet( rocket->pev->flags, FL_KILLME ))
			return true;
	}
	return false;
}

void CTemplateWeapon::SuspendSpot( float time )
{
	if( m_hSpot != NULL )
		static_cast<CLaserSpot *>((CBaseEntity *)m_hSpot )->Suspend( time );
}

void CTemplateWeapon::RemoveSpot()
{
	if( m_hSpot != NULL )
		UTIL_Remove( m_hSpot );
	m_hSpot = NULL;
}

void CTemplateWeapon::UpdateSpot()
{
	if( !( Context()->m_flags & CTemplateWeaponContext::LASER ))
	{
		RemoveSpot();
		return;
	}
	if( m_hSpot == NULL )
	{
		CLaserSpot *spot = CLaserSpot::CreateSpot();
		if( !Template().laserAttractsRockets )
			spot->pev->classname = MAKE_STRING( "eagle_laser" );	// rockets only follow a laser_spot
		spot->pev->scale = Template().laserScale;
		spot->pev->owner = m_pPlayer->edict();
		m_hSpot = spot;
	}
	UTIL_MakeVectors( m_pPlayer->pev->v_angle );
	const Vector start = m_pPlayer->GetGunPosition();
	TraceResult tr;
	UTIL_TraceLine( start, start + gpGlobals->v_forward * 8192.0f, dont_ignore_monsters, m_pPlayer->edict(), &tr );
	UTIL_SetOrigin( m_hSpot, tr.vecEndPos );
}
