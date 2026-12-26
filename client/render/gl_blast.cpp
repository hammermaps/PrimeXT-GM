/*
gl_blast.cpp - flash, shock wave and smoke of explosions

The client starts them when an explosion sprite appears (effect_lights.json, "blast"), so the
server sends nothing. The puffs have no state: everything follows from the time and a seed.
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "gl_common.h"
#include "gl_local.h"
#include "gl_cvars.h"
#include "gl_blast.h"
#include "const.h"

static constexpr int MAX_BLASTS = 8;
static constexpr int PUFFS = 9;
static constexpr float LIFETIME = 4.5f;
static constexpr float FLASH_TIME = 0.14f;
static constexpr float WAVE_TIME = 0.4f;

struct blast_t
{
	Vector	origin;
	Vector	light;	// of the map, taken once
	float	start = -1.0f;	// no explosion
	float	size = 1.0f;
	int		seed = 0;
};

static blast_t g_blasts[MAX_BLASTS];

void Blast_Clear( void )
{
	for( blast_t &blast : g_blasts )
		blast.start = -1.0f;
}

static bool Running( const blast_t &blast, float time )
{
	return blast.start >= 0.0f && time >= blast.start && time - blast.start < LIFETIME;
}

void Blast_Start( const Vector &origin, float scale )
{
	if( !CVAR_TO_BOOL( r_blast_effects ))
		return;

	const float time = GET_CLIENT_TIME();
	blast_t *slot = &g_blasts[0];

	for( blast_t &blast : g_blasts )
	{
		// the sprite is seen in every frame
		if( Running( blast, time ) && time - blast.start < 1.5f && ( blast.origin - origin ).Length() < 64.0f )
			return;
		if( !Running( blast, time ))
			slot = &blast;
		else if( Running( *slot, time ) && blast.start < slot->start )
			slot = &blast;
	}

	if( POINT_CONTENTS( (Vector &)origin ) != CONTENTS_EMPTY )
		return;

	slot->origin = origin;
	slot->light = R_ParticleMapLight( origin );
	slot->start = time;
	slot->size = bound( 0.5f, ( scale > 0.0f ? scale : 3.0f ) / 3.0f, 2.5f );
	slot->seed = RANDOM_LONG( 0, 0xFFFF );
}

// 0 - 1, always the same for one blast and number
static float Random( const blast_t &blast, int number )
{
	const float value = sinf(( blast.seed + number * 131 ) * 12.9898f ) * 43758.5453f;
	return value - floorf( value );
}

static void AddQuad( const Vector &origin, float size, float angle, int shape, float age, float seed, float soft, const Vector4D &color, int rendermode )
{
	const Vector left = GetVLeft(), up = GetVUp();
	const float c = cosf( angle ) * size, s = sinf( angle ) * size;
	const Vector points[4] =
	{
		origin + up * -c + left * -s,
		origin + up * s + left * -c,
		origin + up * c + left * s,
		origin + up * -s + left * c,
	};

	particle_quad_t quad;
	Vector absmin, absmax;
	ClearBounds( absmin, absmax );
	for( int i = 0; i < 4; i++ )
	{
		VectorCopy( points[i], quad.verts[i] );
		AddPointToBounds( points[i], absmin, absmax );
	}
	quad.shape = shape;
	quad.age = age;
	quad.seed = seed;
	quad.soft = soft;

	CTransEntry entry;
	entry.SetRenderParticle( quad, color, tr.whiteTexture, rendermode );
	entry.ComputeViewDistance( absmin, absmax );
	RI->frame.trans_list.AddToTail( entry );
}

void Blast_AddToDrawList( void )
{
	if( !CVAR_TO_BOOL( r_blast_effects ))
		return;

	const float time = GET_CLIENT_TIME();

	for( const blast_t &blast : g_blasts )
	{
		if( !Running( blast, time ))
			continue;

		const float age = time - blast.start;
		const float size = blast.size;

		if( age < FLASH_TIME )
		{
			const float part = age / FLASH_TIME;
			AddQuad( blast.origin, ( 90.0f + 120.0f * part ) * size, 0.0f, PARTICLE_FLASH, part, 0.0f, 48.0f,
				Vector4D( 1.0f, 0.82f, 0.55f, 1.0f - part ), kRenderTransAdd );
		}

		if( age < WAVE_TIME )
		{
			const float part = age / WAVE_TIME;
			AddQuad( blast.origin, ( 30.0f + 330.0f * sqrtf( part )) * size, 0.0f, PARTICLE_SHOCKWAVE, part, 0.0f, 24.0f,
				Vector4D( 1.0f, 1.0f, 1.0f, 1.0f - part ), kRenderTransTexture );
		}

		for( int i = 0; i < PUFFS; i++ )
		{
			const float birth = 0.04f + 0.2f * Random( blast, i * 7 );
			const float life = 2.4f + 1.8f * Random( blast, i * 7 + 1 );
			const float t = age - birth;
			if( t <= 0.0f || t >= life )
				continue;

			const float yaw = Random( blast, i * 7 + 2 ) * M_PI * 2.0f;
			const float height = Random( blast, i * 7 + 3 );
			const float flat = sqrtf( 1.0f - height * height );
			const Vector direction( cosf( yaw ) * flat, sinf( yaw ) * flat, height );
			const float spread = ( 30.0f + 45.0f * Random( blast, i * 7 + 4 )) * size * ( 1.0f - expf( -4.0f * t ));
			const Vector origin = blast.origin + direction * spread + Vector( 0.0f, 0.0f, 10.0f + 16.0f * t );
			const float part = t / life;

			Vector light = blast.light + R_ParticleDynamicLight( origin );
			const float shade = 0.32f + 0.2f * Random( blast, i * 7 + 5 );
			light *= shade;
			const float alpha = 0.7f * Q_min( t * 6.0f, 1.0f ) * ( 1.0f - part );

			AddQuad( origin, ( 24.0f + 52.0f * sqrtf( part )) * size, yaw + t * ( i & 1 ? 0.35f : -0.35f ), PARTICLE_SMOKE, part,
				Random( blast, i * 7 + 6 ), 40.0f, Vector4D( light.x, light.y, light.z, alpha ), kRenderTransTexture );
		}
	}
}
