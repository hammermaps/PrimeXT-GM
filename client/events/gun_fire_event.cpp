/*
 * Shots of the guns in weapons/gun.h and swings of the weapons in weapons/melee.h
 * Copyright (C) 2026 PrimeXT contributors
 * Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
 * Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
 * SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
 */
#include "gun_fire_event.h"
#include "game_event_utils.h"
#include "hud.h"
#include "const.h"
#include "utils.h"
#include "event_api.h"
#include "event_args.h"
#include "customentity.h"
#include "weapons/gun.h"
#include "weapons/melee.h"
#include "weapons/alien_weapons.h"
#include "r_efx.h"

void CGunFireEvent::Execute()
{
	const gun_params_t *gun = GunParams( m_arguments->iparam1 );
	if( !gun )
		return;

	if( IsEventLocal( ))
	{
		const bool last = m_arguments->bparam1 && gun->fireLastAnim >= 0;
		GameEventUtils::SpawnMuzzleflash();
		gEngfuncs.pEventAPI->EV_WeaponAnimation( last ? gun->fireLastAnim : gun->fireAnims[gEngfuncs.pfnRandomLong( 0, gun->numFireAnims - 1 )],
			m_arguments->iparam2 );
	}

	const matrix3x3 camera( GetAngles( ));
	const Vector forward = camera.GetForward(), right = camera.GetRight(), up = camera.GetUp();

	static int shellCount = 0;
	if( const char *shell = gun->shells[gun->shells[1] ? shellCount++ & 1 : 0] )
	{
		const Vector velocity = GetVelocity() + right * gEngfuncs.pfnRandomFloat( 50, 70 ) + up * gEngfuncs.pfnRandomFloat( 100, 150 ) + forward * 25.0f;
		const Vector origin = GetOrigin() + forward * gun->shellOffset.x + right * gun->shellOffset.y + up * gun->shellOffset.z;
		GameEventUtils::EjectBrass( origin, GetAngles(), velocity, gEngfuncs.pEventAPI->EV_FindModelIndex( shell ), TE_BOUNCE_SHELL );
	}

	const Vector direction = forward + m_arguments->fparam1 * right + m_arguments->fparam2 * up;
	GameEventUtils::FireBullet( m_arguments->entindex, camera, GetOrigin(), direction, 2 );
	gEngfuncs.pEventAPI->EV_PlaySound( GetEntityIndex(), GetOrigin(), CHAN_WEAPON, gun->fireSound,
		gEngfuncs.pfnRandomFloat( gun->minVolume, 1.0f ), ATTN_NORM, 0, gEngfuncs.pfnRandomLong( gun->minPitch, gun->maxPitch ));
}

// lightning between two attachments of the weapon
static void WeaponBeam( int entity, int start, int end, float life, float amplitude, const Vector &color )
{
	gEngfuncs.pEfxAPI->R_BeamEnts( BEAMENT_INDEX( entity, start ), BEAMENT_INDEX( entity, end ), gEngfuncs.pEventAPI->EV_FindModelIndex( "sprites/lgtning.spr" ),
		life, 1.0f, amplitude, 190.0f / 255.0f, 30.0f, 0, 10.0f, color.x / 255.0f, color.y / 255.0f, color.z / 255.0f );
}

void CAlienWeaponEvent::Execute()
{
	const int entity = m_arguments->entindex;
	if( m_arguments->iparam1 == WEAPON_SHOCKRIFLE )
	{
		for( int end = 2; end <= 4; end++ )
			WeaponBeam( entity, 1, end, 0.08f, 0.75f, Vector( 0, 253, 253 ));
	}
	else if( m_arguments->iparam1 == WEAPON_DISPLACER && m_arguments->bparam1 == ALIEN_EFFECT_SPIN )
	{
		WeaponBeam( entity, 2, 3, 1.0f, 0.6f, Vector( 96, 128, 16 ));
		WeaponBeam( entity, 3, 2, 1.0f, 0.6f, Vector( 96, 128, 16 ));
		WeaponBeam( entity, 4, 3, 1.0f, 0.6f, Vector( 96, 128, 16 ));
	}
	else if( m_arguments->iparam1 == WEAPON_SPORELAUNCHER )
	{
		const matrix3x3 camera( GetAngles( ));
		Vector origin = GetOrigin() + camera.GetForward() * 16.0f + camera.GetRight() * 8.0f - camera.GetUp() * 20.0f;
		Vector direction = camera.GetForward();
		gEngfuncs.pEfxAPI->R_Sprite_Spray( origin, direction, gEngfuncs.pEventAPI->EV_FindModelIndex( "sprites/tinyspit.spr" ), 8, 210, 25 );
	}
}

void CMeleeSwingEvent::Execute()
{
	const melee_params_t *melee = MeleeParams( m_arguments->iparam1 );
	if( !melee )
		return;

	const bool big = m_arguments->bparam1 != 0;
	const char *sound = big && melee->bigMissSound ? melee->bigMissSound : melee->missSounds[gEngfuncs.pfnRandomLong( 0, melee->numMissSounds - 1 )];
	gEngfuncs.pEventAPI->EV_PlaySound( GetEntityIndex(), GetOrigin(), CHAN_WEAPON, sound, 1.0f, ATTN_NORM, 0, PITCH_NORM );

	if( IsEventLocal( ))
	{
		static int swing = 0;
		gEngfuncs.pEventAPI->EV_WeaponAnimation( big ? melee->bigMissAnim : melee->missAnims[swing++ % 3], 0 );
	}
}
