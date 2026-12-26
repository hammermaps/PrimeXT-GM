/*
effect_messages.cpp - short-lived effects that the server sends
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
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
#include <unordered_map>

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

// lights of env_dlight
struct keyed_light_t
{
	Vector	origin, from;	// moves from one to the other
	float	moved;
	float	radius;
	Vector	color;
	int		entity;		// moves with it
};

static std::unordered_map<int, keyed_light_t> g_lights;
constexpr float LIGHT_MOVE_TIME = 0.12f;	// a little more than the time between two messages
constexpr float LIGHT_BRIGHTNESS = 2.0f;	// like env_dynlight

static Vector LightOrigin( keyed_light_t &light )
{
	if( light.entity > 0 )
	{
		const cl_entity_t *entity = GET_ENTITY( light.entity );
		if( entity && entity->curstate.messagenum == GET_LOCAL_PLAYER()->curstate.messagenum )
			light.origin = light.from = entity->origin;
	}
	const float part = bound( 0.0f, ( GET_CLIENT_TIME() - light.moved ) / LIGHT_MOVE_TIME, 1.0f );
	return light.from + ( light.origin - light.from ) * part;
}

void EffectMessages_Reset( void )
{
	g_lights.clear();
}

void EffectMessages_Frame( void )
{
	for( auto &entry : g_lights )
	{
		keyed_light_t &light = entry.second;
		CDynLight *pl = RendererAPI().AllocDlight( entry.first );
		if( !pl )
			continue;
		RendererAPI().SetupLightParams( pl, LightOrigin( light ), g_vecZero, light.radius, 0.0f, LIGHT_OMNI, DLF_NOSHADOWS | DLF_VANILLA );
		RendererAPI().SetDlightColor( pl, light.color );
		RendererAPI().SetDlightDie( pl, GET_CLIENT_TIME() + 0.05f );
	}
}

static int __MsgFunc_DLight( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pszName, pbuf, iSize );

	const int key = READ_SHORT();
	const int mode = READ_BYTE();
	if( mode == DLIGHT_OFF )
	{
		g_lights.erase( key );
		return 1;
	}

	const Vector origin = ReadCoords();
	if( mode == DLIGHT_MOVE )
	{
		auto it = g_lights.find( key );
		if( it != g_lights.end( ))
		{
			it->second.from = LightOrigin( it->second );
			it->second.origin = origin;
			it->second.moved = GET_CLIENT_TIME();
		}
		return 1;
	}

	keyed_light_t &light = g_lights[key];
	light.origin = light.from = origin;
	light.moved = 0.0f;
	light.radius = READ_SHORT();
	light.color = ReadColor() * LIGHT_BRIGHTNESS;
	light.entity = READ_SHORT();
	return 1;
}

static int __MsgFunc_Streaks( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pszName, pbuf, iSize );

	Vector origin = ReadCoords();
	const Vector base = ReadCoords();
	const int color = READ_BYTE();
	const int count = READ_SHORT();
	const float random = READ_SHORT();
	const float min_life = READ_BYTE() * 0.1f;
	const float max_life = READ_BYTE() * 0.1f;
	const int type = READ_BYTE();
	const float length = READ_BYTE() * 0.1f;

	for( int i = 0; i < count; i++ )
	{
		Vector velocity = base;
		for( int j = 0; j < 3; j++ )
			velocity[j] += RANDOM_FLOAT( -random, random );

		particle_t *particle = gEngfuncs.pEfxAPI->R_TracerParticles( origin, velocity, RANDOM_FLOAT( min_life, max_life ));
		if( !particle )
			break;
		particle->type = (ptype_t)type;
		particle->color = color;
		particle->ramp = length;
	}
	return 1;
}

static int __MsgFunc_Splash( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pszName, pbuf, iSize );

	const int count = READ_SHORT();
	const Vector origin = ReadCoords();
	const Vector dir = ReadCoords();
	const int r = READ_BYTE(), g = READ_BYTE(), b = READ_BYTE();
	const short color = gEngfuncs.pEfxAPI->R_LookupColor( r, g, b );

	for( int i = 0; i < count; i++ )
	{
		particle_t *particle = gEngfuncs.pEfxAPI->R_AllocParticle( NULL );
		if( !particle )
			break;
		const float distance = RANDOM_FLOAT( 0.0f, 31.0f );
		for( int j = 0; j < 3; j++ )
		{
			particle->org[j] = origin[j] + dir[j] * distance + RANDOM_FLOAT( -4.0f, 4.0f );
			particle->vel[j] = RANDOM_FLOAT( -20.0f, 20.0f );
		}
		particle->type = pt_slowgrav;
		particle->color = color;
		particle->die = GET_CLIENT_TIME() + RANDOM_FLOAT( 0.6f, 0.8f );
	}
	return 1;
}

// fuser1: start, fuser2: first scale, fuser3: growth, fuser4: gravity, iuser1: spiral, iuser2: first renderamt,
// vuser1: fade speed and life
static void ParticleCallback( TEMPENTITY *temp, float frametime, float time )
{
	entity_state_t &state = temp->entity.curstate;
	const float age = time - state.fuser1;

	const float fade = state.vuser1.x > 0.0f ? age * state.vuser1.x : state.iuser2 * age / state.vuser1.y;
	state.renderamt = Q_max( state.iuser2 - fade, 0.0f );
	state.scale = Q_max( state.fuser2 + state.fuser3 * age, 0.0001f );	// 0 would be the full size
	if( state.renderamt < 1 || state.scale <= 0.0001f )
		temp->die = time;

	temp->entity.baseline.origin.z -= frametime * 800.0f * state.fuser4;
	if( state.iuser1 )
	{
		const float phase = float( state.iuser1 );
		temp->entity.origin.x += sinf( time * 5.0f + phase ) * 120.0f * frametime;
		temp->entity.origin.y += sinf( time * 7.5f + phase ) * 60.0f * frametime;
	}
}

static int __MsgFunc_SpriteShot( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pszName, pbuf, iSize );

	Vector origin = ReadCoords();
	const Vector velocity = ReadCoords();
	model_t *sprite = gEngfuncs.pfnGetModelByIndex( READ_SHORT( ));
	const int flags = READ_BYTE();
	const int rendermode = READ_BYTE();
	color24 color;
	color.r = READ_BYTE();
	color.g = READ_BYTE();
	color.b = READ_BYTE();
	const int renderamt = READ_BYTE();
	const float life = READ_SHORT() * 0.1f;
	const float size = READ_SHORT() * 0.1f;
	const float gravity = READ_SHORT() * 0.01f;
	const float fade_speed = READ_SHORT() * 0.1f;
	const float scale_speed = READ_SHORT() * 0.1f;
	const int framerate = READ_BYTE();

	TEMPENTITY *temp = sprite ? gEngfuncs.pEfxAPI->CL_TempEntAlloc( origin, sprite ) : NULL;
	if( !temp )
		return 1;

	// sizes are the half of a side in units, the speeds belong to 30 steps in a second
	const float unit = 2.0f / Q_max( sprite->maxs.z - sprite->mins.z, 1.0f );
	entity_state_t &state = temp->entity.curstate;
	state.rendermode = rendermode;
	state.renderfx = kRenderFxNone;
	state.rendercolor = color;
	state.renderamt = renderamt;
	state.scale = size * unit;
	state.fuser1 = GET_CLIENT_TIME();
	state.fuser2 = state.scale;
	state.fuser3 = scale_speed * 30.0f * unit;
	state.fuser4 = gravity;
	state.iuser1 = FBitSet( flags, PARTICLE_FL_SPIRAL ) ? RANDOM_LONG( 1, 1000 ) : 0;
	state.iuser2 = renderamt;
	state.vuser1 = Vector( fade_speed * 30.0f, life, 0.0f );
	state.framerate = framerate > 0 ? framerate : 10.0f;

	temp->entity.baseline.origin = velocity;
	temp->die = GET_CLIENT_TIME() + life;
	temp->flags |= FTENT_CLIENTCUSTOM;
	temp->callback = ParticleCallback;
	if( FBitSet( flags, PARTICLE_FL_ANIMATED ))
		temp->flags |= FTENT_SPRANIMATE | FTENT_SPRANIMATELOOP;
	if( FBitSet( flags, PARTICLE_FL_COLLIDE | PARTICLE_FL_KILL ))
		temp->flags |= FTENT_COLLIDEWORLD;
	if( FBitSet( flags, PARTICLE_FL_KILL ))
		temp->flags |= FTENT_COLLIDEKILL;
	return 1;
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
			volume.splashColor = ReadColor();
			volume.flakeScale = READ_SHORT() / 100.0f;
			volume.speedScale = READ_SHORT() / 100.0f;
		}
	}

	if( RendererAPI().IsInitialized( ))
		RendererAPI().SetPrecipVolume( volume );
	return 1;
}

static int __MsgFunc_NightVision( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pszName, pbuf, iSize );
	const bool active = READ_BYTE() != 0;

	if( RendererAPI().IsInitialized( ))
		RendererAPI().SetNightVision( active );
	return 1;
}

static int __MsgFunc_SkyClouds( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pszName, pbuf, iSize );

	sky_clouds_t clouds = {};
	clouds.active = READ_BYTE() != 0;
	if( clouds.active )
	{
		clouds.coverage = READ_BYTE() / 255.0f;
		clouds.darkness = READ_BYTE() / 255.0f;
		clouds.overcast = READ_BYTE() / 255.0f;
		clouds.brightness = READ_BYTE() / 85.0f;
		clouds.speed = READ_SHORT() / 100.0f;
		clouds.yaw = READ_SHORT();
		clouds.scale = READ_SHORT() / 100.0f;
		clouds.horizon = READ_BYTE();
		clouds.lightning = READ_BYTE();
		clouds.tint = ReadColor();
		Q_strncpy( clouds.texture, READ_STRING(), sizeof( clouds.texture ));
	}
	clouds.fadeTime = READ_SHORT() / 10.0f;

	if( RendererAPI().IsInitialized( ))
		RendererAPI().SetSkyClouds( clouds );
	return 1;
}

// sprites with the look of a visual, see server/visuals.cpp
static int __MsgFunc_VisualFx( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pszName, pbuf, iSize );

	const int type = READ_BYTE();
	const Vector origin = ReadCoords();
	const int sprite = READ_SHORT();
	const int rendermode = READ_BYTE();
	color24 color;
	color.r = READ_BYTE();
	color.g = READ_BYTE();
	color.b = READ_BYTE();
	const int alpha = READ_BYTE();
	const int renderfx = READ_BYTE();
	const float scale = READ_SHORT() / VISUAL_FX_UNIT;
	const float framerate = READ_SHORT() / VISUAL_FX_UNIT;

	model_t *model = gEngfuncs.pfnGetModelByIndex( sprite );
	if( !model )
		return 1;

	const auto setLook = [&]( TEMPENTITY *temp )
	{
		entity_state_t &state = temp->entity.curstate;
		state.rendermode = rendermode;
		state.rendercolor = color;
		state.renderamt = temp->entity.baseline.renderamt = alpha;
		state.renderfx = renderfx;
		state.scale = scale;
	};
	const float time = gEngfuncs.GetClientTime();

	if( type == VISUAL_FX_SPRITE )
	{
		const float life = READ_BYTE() * 0.1f;
		TEMPENTITY *temp = gEngfuncs.pEfxAPI->R_DefaultSprite( const_cast<Vector &>( origin ), sprite, framerate );
		if( !temp )
			return 1;
		setLook( temp );
		if( life > 0.0f )
		{
			temp->die = time + life;
			temp->flags |= FTENT_SPRANIMATELOOP;
		}
		return 1;
	}

	if( type == VISUAL_FX_RISE )
	{
		const float life = READ_BYTE() * 0.1f;
		const Vector velocity = ReadCoords();
		const float fadeTime = READ_BYTE() * 0.1f;
		TEMPENTITY *temp = gEngfuncs.pEfxAPI->CL_TempEntAlloc( const_cast<Vector &>( origin ), model );
		if( !temp )
			return 1;
		setLook( temp );
		temp->entity.baseline.origin = velocity;
		temp->die = time + life;
		if( fadeTime > 0.0f )
		{
			temp->flags |= FTENT_FADEOUT;
			temp->fadeSpeed = 1.0f / fadeTime;
		}
		return 1;
	}

	// like R_Sprite_Spray of the engine
	const Vector direction = ReadCoords();
	const int count = READ_BYTE();
	const float speed = READ_BYTE() * 2.0f;
	const float noise = READ_BYTE() / 100.0f;
	const float noiseUp = std::min( noise * 1.5f, 1.0f );
	for( int i = 0; i < count; i++ )
	{
		TEMPENTITY *temp = gEngfuncs.pEfxAPI->CL_TempEntAlloc( const_cast<Vector &>( origin ), model );
		if( !temp )
			break;
		setLook( temp );
		temp->flags |= FTENT_SLOWGRAVITY | FTENT_FADEOUT;
		temp->fadeSpeed = 2.0f;
		temp->die = time + 0.35f;
		temp->entity.curstate.framerate = 0.5f;
		temp->entity.curstate.frame = RANDOM_LONG( 0, (int)temp->frameMax );
		const Vector spread( RANDOM_FLOAT( -noise, noise ), RANDOM_FLOAT( -noise, noise ), RANDOM_FLOAT( 0.0f, noiseUp ));
		temp->entity.baseline.origin = ( direction + spread ) * RANDOM_FLOAT( speed * 0.8f, speed * 1.2f );
	}
	return 1;
}

void EffectMessages_Init( void )
{
	HOOK_MESSAGE( DLight );
	HOOK_MESSAGE( Streaks );
	HOOK_MESSAGE( Splash );
	HOOK_MESSAGE( SpriteShot );
	HOOK_MESSAGE( Fog );
	HOOK_MESSAGE( WeatherVolume );
	HOOK_MESSAGE( SkyClouds );
	HOOK_MESSAGE( NightVision );
	HOOK_MESSAGE( Smoke );
	HOOK_MESSAGE( BreakModel );
	HOOK_MESSAGE( VisualFx );
}
