/*
effect_messages.cpp - short-lived effects that the server sends
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "hud.h"
#include "utils.h"
#include "parsemsg.h"
#include "triangleapi.h"
#include "r_efx.h"
#include "com_model.h"
#include "studio.h"
#include "effect_messages.h"
#include "fx_flags.h"
#include "render_api/renderer_public.h"
#include <algorithm>

static Vector ReadCoords( void )
{
	Vector v;
	v.x = READ_COORD();
	v.y = READ_COORD();
	v.z = READ_COORD();
	return v;
}

// fuser1: start, fuser2: first scale, fuser3: growth, iuser1: fades, iuser2: first renderamt
static void SmokeCallback( TEMPENTITY *temp, float frametime, float time )
{
	entity_state_t &state = temp->entity.curstate;

	if( state.iuser1 && temp->frameMax > 0.0f )
		state.renderamt = state.iuser2 * bound( 0.0f, 1.0f - state.frame / temp->frameMax, 1.0f );

	if( state.fuser3 != 0.0f )
	{
		state.scale = state.fuser2 * ( 1.0f + state.fuser3 * ( time - state.fuser1 ));
		if( state.scale <= 0.0f )
		{
			state.scale = 0.0001f;	// 0 would be the full size
			temp->die = time;
		}
	}
}

static int __MsgFunc_Smoke( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pszName, pbuf, iSize );

	const int flags = READ_BYTE();
	Vector origin = ReadCoords();
	const int sprite = READ_SHORT();
	const float scale = READ_SHORT() / SMOKE_SCALE_UNIT;
	const float framerate = READ_BYTE();
	float speed = READ_SHORT();
	float height = READ_SHORT();
	int rendermode = READ_BYTE();
	int renderamt = READ_BYTE();
	color24 color;
	color.r = READ_BYTE();
	color.g = READ_BYTE();
	color.b = READ_BYTE();
	const Vector dir = FBitSet( flags, SMOKE_FL_DIRECTED ) ? ReadCoords() : Vector( 0.0f, 0.0f, 1.0f );
	const float growth = FBitSet( flags, SMOKE_FL_SCALE_SPEED ) ? READ_SHORT() / SMOKE_SCALE_UNIT : 0.0f;

	// values that are not set are those of TE_SMOKE
	if( speed == 0.0f && height == 0.0f )
	{
		speed = 30.0f;
		height = 20.0f;
	}
	if( !renderamt )
		renderamt = 255;
	if( !rendermode )
		rendermode = kRenderTransAlpha;
	if( !color.r && !color.g && !color.b )
		color.r = color.g = color.b = RANDOM_LONG( 20, 35 );

	origin.z += height;
	TEMPENTITY *temp = gEngfuncs.pEfxAPI->R_DefaultSprite( origin, sprite, framerate );
	if( !temp )
		return 1;

	entity_state_t &state = temp->entity.curstate;
	state.rendermode = rendermode;
	state.renderfx = kRenderFxNone;
	state.rendercolor = color;
	state.renderamt = renderamt;
	state.scale = scale;
	temp->entity.baseline.origin = dir * speed;

	if( growth != 0.0f || FBitSet( flags, SMOKE_FL_FADE ))
	{
		state.fuser1 = gEngfuncs.GetClientTime();
		state.fuser2 = scale;
		state.fuser3 = growth;
		state.iuser1 = FBitSet( flags, SMOKE_FL_FADE ) ? 1 : 0;
		state.iuser2 = renderamt;
		temp->flags |= FTENT_CLIENTCUSTOM;
		temp->callback = SmokeCallback;
	}
	return 1;
}

static int BodyCount( const model_t *model )
{
	const studiohdr_t *header = ( model->type == mod_studio ) ? (const studiohdr_t *)model->cache.data : NULL;
	if( !header )
		return 1;

	int count = 1;
	const mstudiobodyparts_t *parts = (const mstudiobodyparts_t *)((const byte *)header + header->bodypartindex );
	for( int i = 0; i < header->numbodyparts; i++ )
		count *= Q_max( parts[i].nummodels, 1 );
	return count;
}

// like R_BreakModel of the engine, but the pieces can be scaled
static int __MsgFunc_BreakModel( const char *pszName, int iSize, void *pbuf )
{
	constexpr float SHARD_VOLUME = 12.0f, SPEED = 100.0f;
	constexpr int MAX_SHARDS = 100;

	BEGIN_READ( pszName, pbuf, iSize );

	const Vector center = ReadCoords();
	const Vector size = ReadCoords();
	const Vector velocity = ReadCoords();
	const int modelIndex = READ_SHORT();
	int count = READ_BYTE();
	const int flags = READ_BYTE();
	const float scale = READ_SHORT() / BREAKMODEL_SCALE_UNIT;

	model_t *model = gEngfuncs.pfnGetModelByIndex( modelIndex );
	if( !model )
		return 1;

	const int type = flags & BREAK_TYPEMASK;
	const int bodies = BodyCount( model );
	const float time = gEngfuncs.GetClientTime();

	if( count == 0 )
		count = ( size.x * size.y + size.y * size.z + size.z * size.x ) / ( 3.0f * SHARD_VOLUME * SHARD_VOLUME );
	count = std::min( count, MAX_SHARDS );

	for( int i = 0; i < count; i++ )
	{
		Vector origin;
		bool found = false;
		for( int j = 0; j < 32 && !found; j++ )
		{
			for( int k = 0; k < 3; k++ )
				origin[k] = center[k] + RANDOM_FLOAT( -0.5f, 0.5f ) * size[k];
			found = gEngfuncs.PM_PointContents( origin, NULL ) != CONTENTS_SOLID;
		}
		if( !found )
			continue;

		TEMPENTITY *temp = gEngfuncs.pEfxAPI->CL_TempEntAlloc( origin, model );
		if( !temp )
			break;

		cl_entity_t &entity = temp->entity;
		temp->hitSound = type;	// for the sound on collision
		temp->frameMax = model->numframes - 1;
		temp->flags |= FTENT_COLLIDEWORLD | FTENT_FADEOUT | FTENT_SLOWGRAVITY;

		if( model->type == mod_sprite )
			entity.curstate.frame = RANDOM_LONG( 0, Q_max( (int)temp->frameMax, 0 ));
		else if( model->type == mod_studio )
			entity.curstate.body = RANDOM_LONG( 0, bodies - 1 );

		if( RANDOM_LONG( 0, 255 ) < 200 )
		{
			temp->flags |= FTENT_ROTATE;
			for( int k = 0; k < 3; k++ )
				entity.baseline.angles[k] = RANDOM_FLOAT( -256.0f, 255.0f );
		}
		if( FBitSet( flags, BREAK_SMOKE ) && RANDOM_LONG( 0, 255 ) < 100 )
			temp->flags |= FTENT_SMOKETRAIL;

		const bool transparent = type == BREAK_GLASS || FBitSet( flags, BREAK_TRANS );
		entity.curstate.rendermode = transparent ? kRenderTransTexture : kRenderNormal;
		entity.curstate.renderamt = entity.baseline.renderamt = transparent ? 128 : 255;
		entity.curstate.scale = scale > 0.0f ? scale : 1.0f;

		entity.baseline.origin.x = velocity.x + RANDOM_FLOAT( -SPEED, SPEED );
		entity.baseline.origin.y = velocity.y + RANDOM_FLOAT( -SPEED, SPEED );
		entity.baseline.origin.z = velocity.z + RANDOM_FLOAT( 0.0f, SPEED );
		temp->die = time + 2.5f + RANDOM_FLOAT( 0.0f, 1.0f );
	}
	return 1;
}

static Vector ReadColor( void )
{
	Vector color;
	color.x = READ_BYTE();
	color.y = READ_BYTE();
	color.z = READ_BYTE();
	return color * ( 1.0f / 255.0f );
}

static int __MsgFunc_Fog( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pszName, pbuf, iSize );

	fog_params_t fog;
	const int flags = READ_BYTE();
	fog.active = FBitSet( flags, FOG_FL_ACTIVE ) != 0;
	fog.sky = FBitSet( flags, FOG_FL_SKY ) != 0;
	fog.color = ReadColor();
	fog.density = READ_LONG() / FOG_DENSITY_UNIT;
	fog.start = READ_LONG();
	fog.height = READ_LONG();
	fog.fadeTime = READ_LONG() * 0.001f;

	if( RendererAPI().IsInitialized( ))
		RendererAPI().SetFog( fog );
	return 1;
}

static int __MsgFunc_WeatherVolume( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pszName, pbuf, iSize );

	precip_volume_t volume = {};
	volume.key = READ_SHORT();
	volume.flags = READ_BYTE();
	if( FBitSet( volume.flags, PRECIP_VOL_ACTIVE ))
	{
		volume.center = ReadCoords();
		volume.size = ReadCoords();
		if( !FBitSet( volume.flags, PRECIP_VOL_MOVED ))
		{
			volume.dripsPerSecond = READ_SHORT();
			volume.color = ReadColor();
			volume.alpha = READ_BYTE() / 255.0f;
		}
	}

	if( RendererAPI().IsInitialized( ))
		RendererAPI().SetPrecipVolume( volume );
	return 1;
}

void EffectMessages_Init( void )
{
	HOOK_MESSAGE( Fog );
	HOOK_MESSAGE( WeatherVolume );
	HOOK_MESSAGE( Smoke );
	HOOK_MESSAGE( BreakModel );
}
