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
#include "projectiles.h"
#include "ggrenade.h"
#include "entities/rpg_rocket.h"
#include "entities/apache_rocket.h"
#include "entities/crossbow_bolt.h"
#include "entities/bullsquid_split.h"
#include "entities/bigmomma_mortar.h"
#include "entities/grenade_round.h"
#include "monsters/hornet.h"
#include "entities/spore.h"
#include "entities/shock_beam.h"
#include "entities/displacer_ball.h"
#include "entities/op4mortar.h"
#include "entities/gonome_guts.h"
#include "entities/pitdrone_spike.h"
#include "entities/charged_bolt.h"
#include "entities/geneworm_effects.h"

namespace
{
	typedef CBaseEntity *(*launch_function_t)( const projectile_launch_t &launch, float speed );

	struct projectile_type_t
	{
		const char		*name;
		const char		*classname;
		float			speed;
		launch_function_t	launch;
	};

	// Spawns the class with position, angles and owner. Its own speed stays if there is none given.
	template <const char *const &CLASSNAME>
	CBaseEntity *LaunchClass( const projectile_launch_t &launch, float speed )
	{
		CBaseEntity *projectile = CBaseEntity::Create( (char *)CLASSNAME, launch.origin, launch.angles, launch.owner->edict( ));
		if ( projectile )
			projectile->SetAbsVelocity( launch.direction * speed );
		return projectile;
	}

	const char *const CLASS_ENERGY_BALL = "controller_energy_ball";
	const char *const CLASS_HVR_ROCKET = "hvr_rocket";
	const char *const CLASS_HORNET = "hornet";
	const char *const CLASS_NAIL = "nail";
	const char *const CLASS_FLYBALL = "flyball";

	CBaseEntity *LaunchRocket( const projectile_launch_t &launch, float speed )
	{
		// starts in an arc and falls until the motor starts
		CBaseEntity *rocket = CBaseEntity::Create( "rpg_rocket", launch.origin, launch.angles, launch.owner->edict( ));
		if ( rocket && launch.speed > 0.0f )
			rocket->SetAbsVelocity( rocket->GetAbsVelocity().Normalize() * speed );
		return rocket;
	}

	CBaseEntity *LaunchRocketStraight( const projectile_launch_t &launch, float speed )
	{
		CBaseEntity *rocket = CBaseEntity::Create( "rpg_rocket", launch.origin, launch.angles, launch.owner->edict( ));
		if ( rocket )
		{
			rocket->pev->movetype = MOVETYPE_FLY;
			rocket->SetAbsVelocity( launch.direction * speed );
		}
		return rocket;
	}

	CBaseEntity *LaunchBolt( const projectile_launch_t &launch, float speed )
	{
		if ( launch.speed <= 0.0f && UTIL_PointContents( launch.origin ) == CONTENTS_WATER )
			speed *= 0.5f;
		CCrossbowBolt *bolt = CCrossbowBolt::BoltCreate();
		UTIL_SetOrigin( bolt, launch.origin );
		bolt->SetAbsAngles( launch.angles );
		bolt->pev->owner = launch.owner->edict();
		bolt->SetAbsVelocity( launch.direction * speed );
		bolt->pev->speed = speed;
		bolt->SetLocalAvelocity( Vector( 0.0f, 0.0f, 10.0f ));
		return bolt;
	}

	CBaseEntity *LaunchBoltExplosive( const projectile_launch_t &launch, float speed )
	{
		CBaseEntity *bolt = LaunchBolt( launch, speed );
		SetBits( bolt->pev->spawnflags, SF_CROSSBOW_BOLT_EXPLOSIVE );
		return bolt;
	}

	CBaseEntity *LaunchDart( const projectile_launch_t &launch, float speed )
	{
		CBaseEntity *hornet = LaunchClass<CLASS_HORNET>( launch, speed );
		if ( hornet )
			hornet->SetThink( &CHornet::StartDart );
		return hornet;
	}

	CBaseEntity *LaunchContactGrenade( const projectile_launch_t &launch, float speed )
	{
		return CGrenade::ShootContact( launch.owner->pev, launch.origin, launch.direction * speed );
	}

	CBaseEntity *LaunchHandGrenade( const projectile_launch_t &launch, float speed )
	{
		return CGrenade::ShootTimed( launch.owner->pev, launch.origin, launch.direction * speed, launch.time > 0.0f ? launch.time : 2.5f );
	}

	CBaseEntity *LaunchGrenadeRound( const projectile_launch_t &launch, float speed )
	{
		return CGrenadeRound::Shoot( launch.owner, launch.origin, launch.angles, launch.direction, speed, launch.time > 0.0f ? launch.time : 2.5f );
	}

	CBaseEntity *LaunchSpit( const projectile_launch_t &launch, float speed )
	{
		return CSquidSpit::Shoot( launch.owner->pev, launch.origin, launch.direction * speed );
	}

	CBaseEntity *LaunchToxicSpit( const projectile_launch_t &launch, float speed )
	{
		return CSquidToxicSpit::Shoot( launch.owner->pev, launch.origin, launch.direction * speed );
	}

	CBaseEntity *LaunchGuts( const projectile_launch_t &launch, float speed )
	{
		return CGonomeGuts::Shoot( launch.owner, launch.origin, launch.direction * speed );
	}

	CBaseEntity *LaunchMortar( const projectile_launch_t &launch, float speed )
	{
		return CBMortar::Shoot( launch.owner->edict(), launch.origin, launch.direction * speed );
	}

	template <CSpore::Type TYPE>
	CBaseEntity *LaunchSpore( const projectile_launch_t &launch, float speed )
	{
		return CSpore::Shoot( launch.owner, launch.origin, launch.angles, launch.direction * speed, TYPE, launch.time );
	}

	template <class T>
	CBaseEntity *LaunchBall( const projectile_launch_t &launch, float speed )
	{
		return T::Shoot( launch.owner, launch.origin, launch.angles, launch.direction * speed );
	}

	CBaseEntity *LaunchShell( const projectile_launch_t &launch, float speed )
	{
		return CMortarShell::Shoot( launch.owner, launch.origin, launch.direction * speed );
	}

	const projectile_type_t g_types[] =
	{
		{ "rpg_rocket", "rpg_rocket", 250.0f, LaunchRocket },
		{ "rpg_rocket straight", "rpg_rocket", 250.0f, LaunchRocketStraight },
		{ "grenade", "grenade", 800.0f, LaunchContactGrenade },
		{ "AR grenade", "grenade", 800.0f, LaunchContactGrenade },
		{ "hand grenade", "grenade", 600.0f, LaunchHandGrenade },
		{ "grenaderound", "grenaderound", 600.0f, LaunchGrenadeRound },
		{ "crossbow_bolt", "crossbow_bolt", 2000.0f, LaunchBolt },
		{ "crossbow_bolt explosive", "crossbow_bolt", 2000.0f, LaunchBoltExplosive },
		{ "hornet", "hornet", 300.0f, LaunchClass<CLASS_HORNET> },
		{ "hornet dart", "hornet", 1200.0f, LaunchDart },
		{ "squidspit", "squidspit", 900.0f, LaunchSpit },
		{ "squidtoxicspit", "squidtoxicspit", 900.0f, LaunchToxicSpit },
		{ "nail", "nail", 1000.0f, LaunchClass<CLASS_NAIL> },
		{ "flyball", "flyball", 1000.0f, LaunchClass<CLASS_FLYBALL> },
		{ "gonomeguts", "gonomeguts", CGonomeGuts::SPEED, LaunchGuts },
		{ "pitdronespike", "pitdronespike", CPitdroneSpike::SPEED, LaunchBall<CPitdroneSpike> },
		{ "charged_bolt", "charged_bolt", CChargedBolt::SPEED, LaunchBall<CChargedBolt> },
		{ "env_genewormcloud", "env_genewormcloud", CGeneWormCloud::SPEED, LaunchBall<CGeneWormCloud> },
		{ "bmortar", "bmortar", 800.0f, LaunchMortar },
		{ "controller_energy_ball", "controller_energy_ball", 0.0f, LaunchClass<CLASS_ENERGY_BALL> },
		{ "spore", "spore", 800.0f, LaunchSpore<CSpore::THROWN> },
		{ "spore bouncy", "spore", 800.0f, LaunchSpore<CSpore::LAUNCHED> },
		{ "spore rocket", "spore", 1200.0f, LaunchSpore<CSpore::ROCKET> },
		{ "shock_beam", "shock_beam", CShockBeam::SPEED, LaunchBall<CShockBeam> },
		{ "displacer_ball", "displacer_ball", CDisplacerBall::SPEED, LaunchBall<CDisplacerBall> },
		{ "mortar_shell", "mortar_shell", 600.0f, LaunchShell },
		{ "hvr_rocket", "hvr_rocket", 100.0f, LaunchClass<CLASS_HVR_ROCKET> },
	};

	const projectile_type_t *FindType( const char *name )
	{
		for ( const projectile_type_t &type : g_types )
		{
			if ( FStrEq( type.name, name ))
				return &type;
		}
		return nullptr;
	}
}

bool PrecacheProjectile( CBaseEntity *user, const char *name )
{
	const projectile_type_t *type = FindType( name );
	if ( !type )
	{
		ALERT( at_error, "%s \"%s\": there is no projectile \"%s\"\n", user->GetClassname(), user->GetTargetname(), name );
		return false;
	}
	UTIL_PrecacheOther( type->classname );
	return true;
}

CBaseEntity *LaunchProjectile( const projectile_launch_t &launch )
{
	const projectile_type_t *type = FindType( launch.name );
	if ( !type )
		return nullptr;

	float speed = launch.speed > 0.0f ? launch.speed : type->speed;
	if ( speed <= 0.0f )
		speed = gSkillData.controllerSpeedBall;
	CBaseEntity *projectile = type->launch( launch, speed );
	if ( projectile && launch.damage > 0.0f )
		projectile->pev->dmg = launch.damage;
	return projectile;
}
