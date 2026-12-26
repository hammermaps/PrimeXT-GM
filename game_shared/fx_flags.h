/*
fx_flags.h - flags and units of effect messages
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#pragma once

// message Inventory
#define INVENTORY_SHOW_IN_HISTORY	BIT( 0 )

// message WeaponLimit
#define WEAPON_LIMIT_CLIP	0	// weapon id, size of the clip or 0 for the usual one
#define WEAPON_LIMIT_AMMO	1	// type of the ammo, most that can be carried

// message "Smoke"
#define SMOKE_FL_DIRECTED		(1<<0)	// a direction follows
#define SMOKE_FL_FADE			(1<<1)	// becomes transparent until its end
#define SMOKE_FL_SCALE_SPEED	(1<<2)	// the growth follows
#define SMOKE_SCALE_UNIT		100.0f

// message "WeatherVolume"
#define PRECIP_VOL_ACTIVE		(1<<0)
#define PRECIP_VOL_SNOW		(1<<1)
#define PRECIP_VOL_ROUND		(1<<2)
#define PRECIP_VOL_NO_SPLASHES	(1<<3)
#define PRECIP_VOL_MOVED		(1<<4)	// only the place has changed

// body of env_mirror
#define MIRROR_OFF		1

// message "DLight"
enum { DLIGHT_OFF = 0, DLIGHT_ON, DLIGHT_MOVE };

// message "SpriteShot", spawnflags of particle_shooter
#define PARTICLE_FL_REPEATABLE	(1<<0)
#define PARTICLE_FL_SPIRAL		(1<<1)
#define PARTICLE_FL_COLLIDE		(1<<2)
#define PARTICLE_FL_ANIMATED	(1<<4)
#define PARTICLE_FL_ACTIVE		(1<<5)
#define PARTICLE_FL_KILL		(1<<6)	// as soon as it hits something

// message "Fog"
#define FOG_FL_ACTIVE		(1<<0)
#define FOG_FL_SKY			(1<<1)
#define FOG_DENSITY_UNIT	10000000.0f

// message "VisualFx", see server/visuals.cpp
enum { VISUAL_FX_SPRITE = 0, VISUAL_FX_SPRAY, VISUAL_FX_RISE };
#define VISUAL_FX_UNIT		100.0f	// of scale and framerate

// message "BreakModel"
#define BREAKMODEL_SCALE_UNIT	100.0f
