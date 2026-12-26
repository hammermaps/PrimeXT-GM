/*
 * Attacks of the weapons that are described by templates/weapons.json
 * Copyright (C) 2026 PrimeXT contributors
 * Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
 * Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
 * SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
 */
#include "template_weapon_event.h"
#include "game_event_utils.h"
#include "hud.h"
#include "const.h"
#include "utils.h"
#include "event_api.h"
#include "event_args.h"
#include "r_efx.h"
#include <vector>
#include "weapons/template_weapon.h"

static float RandomValue( const weapon_range_t &range )
{
	return range.min < range.max ? gEngfuncs.pfnRandomFloat( range.min, range.max ) : range.min;
}

static Vector Place( const weapon_offset_t &offset, const matrix3x3 &camera )
{
	return camera.GetForward() * offset.forward + camera.GetRight() * offset.side + camera.GetUp() * offset.up;
}

static void PlaySound( const weapon_sound_t &sound, int entity, Vector origin )
{
	if( sound.waves.empty() || sound.looped )	// the server starts and stops the looped ones
		return;
	const std::string &wave = sound.waves[gEngfuncs.pfnRandomLong( 0, (int)sound.waves.size() - 1 )];
	gEngfuncs.pEventAPI->EV_PlaySound( entity, origin, sound.channel, WeaponTemplates_Keep( wave ), RandomValue( sound.volume ), sound.attenuation, 0, (int)RandomValue( sound.pitch ));
}

struct delayed_shell_t
{
	float	time;
	int		entity;
	bool	local;
	const std::string *model;
	weapon_template_ptr source;		// holds the attack
	const weapon_fire_t *fire;
};

static std::vector<delayed_shell_t> g_shells;

static void EjectShell( const delayed_shell_t &shell, Vector origin, const Vector &angles, const Vector &shooterVelocity )
{
	const weapon_fire_t &fire = *shell.fire;
	const matrix3x3 camera( angles );
	if( fire.shellAttachment > 0 && shell.local )
		origin = gEngfuncs.GetViewModel()->attachment[fire.shellAttachment - 1];
	else
		origin += Place( fire.shellOffset, camera );
	const Vector velocity = shooterVelocity + camera.GetRight() * ( fire.shellLeftSide ? -1.0f : 1.0f ) * RandomValue( fire.shellSide ) +
		camera.GetUp() * RandomValue( fire.shellUp ) + camera.GetForward() * RandomValue( fire.shellForward );
	GameEventUtils::EjectBrass( origin, angles, velocity, gEngfuncs.pEventAPI->EV_FindModelIndex( WeaponTemplates_Keep( *shell.model )), fire.shellSound );
}

void TemplateWeapon_NewMap()
{
	g_shells.clear();
}

void TemplateWeapon_RunFrame()
{
	for( size_t i = 0; i < g_shells.size(); )
	{
		const delayed_shell_t shell = g_shells[i];
		if( shell.time > gEngfuncs.GetClientTime( ))
		{
			i++;
			continue;
		}
		g_shells.erase( g_shells.begin() + i );
		if( const cl_entity_t *shooter = gEngfuncs.GetEntityByIndex( shell.entity ))
		{
			Vector origin = shooter->origin, angles = shooter->angles;
			if( shell.local )
			{
				Vector height;
				gEngfuncs.pEventAPI->EV_LocalPlayerViewheight( height );
				origin += height;
				gEngfuncs.GetViewAngles( angles );
			}
			EjectShell( shell, origin, angles, g_vecZero );
		}
	}
}

void CTemplateWeaponEvent::Execute()
{
	const weapon_template_ptr source = WeaponTemplates_FindBehavior( m_arguments->iparam1 & 255 );
	if( !source )
		return;
	const weapon_fire_t &fire = source->fire[( m_arguments->iparam1 & TEMPLATE_EVENT_ALT ) != 0];
	const matrix3x3 camera( GetAngles( ));
	const Vector forward = camera.GetForward(), right = camera.GetRight(), up = camera.GetUp();

	PlaySound( fire.sound, GetEntityIndex(), GetOrigin( ));
	PlaySound( fire.soundAdditional, GetEntityIndex(), GetOrigin( ));

	if( fire.muzzleflash && IsEventLocal( ))
		GameEventUtils::SpawnMuzzleflash();

	if( !fire.shellModel.empty( ))
	{
		static int shellCount = 0;
		for( int i = 0; i < fire.shells; i++ )
		{
			const bool other = !fire.shellModelAlternating.empty() && ( shellCount++ & 1 );
			const delayed_shell_t shell = { gEngfuncs.GetClientTime() + fire.shellDelay, GetEntityIndex(), IsEventLocal(),
				other ? &fire.shellModelAlternating : &fire.shellModel, source, &fire };
			if( fire.shellDelay > 0.0f )
				g_shells.push_back( shell );
			else
				EjectShell( shell, GetOrigin(), GetAngles(), GetVelocity( ));
		}
	}

	if( !fire.spraySprite.empty( ))
	{
		Vector origin = GetOrigin() + Place( fire.sprayOffset, camera );
		Vector direction = forward;
		gEngfuncs.pEfxAPI->R_Sprite_Spray( origin, direction, gEngfuncs.pEventAPI->EV_FindModelIndex( WeaponTemplates_Keep( fire.spraySprite )),
			fire.sprayCount, fire.spraySpeed, (int)( fire.spraySpread * 100.0f ));
	}

	if( fire.type != weapon_fire_t::BULLETS )
		return;
	for( int i = 0; i < fire.bullets; i++ )
	{
		// a single bullet brings its direction, several their spread
		float x = m_arguments->fparam1, y = m_arguments->fparam2;
		if( fire.bullets > 1 )
		{
			x *= gEngfuncs.pfnRandomFloat( -0.5f, 0.5f ) + gEngfuncs.pfnRandomFloat( -0.5f, 0.5f );
			y *= gEngfuncs.pfnRandomFloat( -0.5f, 0.5f ) + gEngfuncs.pfnRandomFloat( -0.5f, 0.5f );
		}
		GameEventUtils::FireBullet( m_arguments->entindex, camera, GetOrigin(), forward + right * x + up * y, fire.tracerFreq );
	}
}
