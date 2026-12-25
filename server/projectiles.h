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
// Projectiles that map entities (func_tankrocket, env_blowercannon) launch by name.
// The names are those of halflife-featureful, for example "crossbow_bolt explosive".

#pragma once
#include "cbase.h"

struct projectile_launch_t
{
	const char	*name;
	Vector		origin;
	Vector		angles;
	Vector		direction;
	CBaseEntity	*owner;		// doesn't collide with it and gets the kills
	float		speed = 0.0f;	// 0 is the usual speed of the projectile
	float		damage = 0.0f;	// 0 is the usual one
	float		time = 0.0f;	// until a grenade explodes, 0 is the usual time
};

// false and a message if there is no such projectile
bool PrecacheProjectile( CBaseEntity *user, const char *name );
CBaseEntity *LaunchProjectile( const projectile_launch_t &launch );
