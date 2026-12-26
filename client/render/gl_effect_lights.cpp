/*
gl_effect_lights.cpp - light of glowing sprites, models and beams (scripts/effect_lights.json)

Whatever is visible and has an entry in the file gets a light that moves, grows and fades with
it, so the server needs no messages for it. The point lights of the engine for entities
(TE_ELIGHT) are drawn here too.
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "gl_common.h"
#include "gl_local.h"
#include "gl_cvars.h"
#include "gl_effect_lights.h"
#include "gl_blast.h"
#include "effect_light_set.h"
#include "enginecallback.h"
#include "beamdef.h"
#include "customentity.h"
#include "const.h"
#include <algorithm>
#include <string>
#include <unordered_map>
#include <vector>

static constexpr int FIRST_SLOT = MAX_DLIGHTS - MAX_EFFECT_DLIGHTS;
static constexpr int ENGINE_ELIGHTS = 128;
static constexpr float MERGE_DISTANCE = 48.0f;	// sprites at the same place are one effect
static constexpr float KEEP_TIME = 0.1f;	// an own light is removed as soon as its effect is gone
static constexpr float FULL_BEAM_LENGTH = 64.0f;
static constexpr float BEAM_IMPORTANCE = 0.25f;	// a ball with beams has the color of the ball
static const char *FILE_NAME = "scripts/effect_lights.json";

struct light_source_t
{
	const effect_light_t	*light = nullptr;
	sprite_light_t			sprite;
};

struct candidate_t
{
	int		key;
	Vector	origin, color;
	float	radius;
	bool	shadows;
	float	score;
};

static CEffectLightSet g_lightSet;
static std::unordered_map<const model_t *, light_source_t> g_entitySources, g_beamSources;	// also those without a light
static std::vector<candidate_t> g_candidates;
static int g_updatedFrame = -1;

bool EffectLights_Enabled( void )
{
	return r_effect_lights && r_effect_lights->value >= 1.0f;
}

static void LoadFile( void )
{
	g_lightSet.Clear();
	g_entitySources.clear();
	g_beamSources.clear();

	int length = 0;
	byte *file = gEngfuncs.COM_LoadFile( (char *)FILE_NAME, 5, &length );
	if( !file )
		return;
	std::vector<std::string> errors;
	g_lightSet.Read( std::string_view( (const char *)file, length ), FILE_NAME, errors );
	gEngfuncs.COM_FreeFile( file );
	for( const std::string &message : errors )
		gEngfuncs.Con_Printf( "^1Error:^7 %s\n", message.c_str( ));
}

void EffectLights_Init( void )
{
	ADD_COMMAND( "r_effect_lights_reload", LoadFile );
}

void EffectLights_NewMap( void )
{
	g_candidates.clear();
	LoadFile();
}

static const light_source_t *FindSource( const model_t *model, bool beam )
{
	auto &sources = beam ? g_beamSources : g_entitySources;
	const auto it = sources.find( model );
	if( it != sources.end( ))
		return it->second.light ? &it->second : nullptr;

	light_source_t &source = sources[model];
	source.light = beam ? g_lightSet.ForBeam( model->name ) : g_lightSet.ForEntity( model->name );
	if( !source.light )
		return nullptr;
	if( model->type == mod_sprite )
	{
		int length = 0;
		if( byte *file = gEngfuncs.COM_LoadFile( (char *)model->name, 5, &length ))
		{
			MeasureSpriteLight( file, length, source.sprite );
			gEngfuncs.COM_FreeFile( file );
		}
	}
	return &source;
}

static float Flicker( const effect_light_t &light, int key )
{
	if( light.flicker <= 0.0f )
		return 1.0f;
	const float time = GET_CLIENT_TIME() * 10.0f + ( key & 1023 );
	const float wave = sinf( time * 1.7f ) + sinf( time * 2.9f + 1.0f ) + sinf( time * 4.3f + 2.0f );
	return 1.0f - light.flicker * ( 0.5f + wave / 6.0f );
}

// importance: a change of the flicker must not change which one of two lights is chosen
static void AddLight( int key, const Vector &origin, float radius, const Vector &color, bool shadows, float importance = 1.0f )
{
	const float brightness = color.MaxCoord();
	if( radius < 8.0f || brightness < 0.02f )
		return;
	// r_light_budget ranks the lights in the same way
	const float coverage = radius / Q_max( ( origin - tr.cached_vieworigin ).Length(), radius );
	g_candidates.push_back({ key, origin, color, radius, shadows, brightness * importance * coverage * coverage });
}

static void AddSource( int key, const light_source_t &source, const Vector &origin, const color24 &tint, float amount, float scale, float importance = 1.0f )
{
	const effect_light_t &light = *source.light;
	const float *own = light.hasColor ? light.color : source.sprite.color;
	Vector color( own[0], own[1], own[2] );
	if( tint.r || tint.g || tint.b )	// black is the same as white
		color = color * Vector( tint.r / 255.0f, tint.g / 255.0f, tint.b / 255.0f );
	const float flicker = Flicker( light, key );
	color = color * ( light.brightness * amount * flicker );
	AddLight( key, origin, light.radius * sqrtf( bound( 0.1f, scale, 9.0f )), color, light.shadows, importance / Q_max( flicker, 0.01f ));
}

void EffectLights_AddEntity( const cl_entity_t *entity )
{
	if( !EffectLights_Enabled() || !entity->model || ( entity->model->type != mod_sprite && entity->model->type != mod_studio ))
		return;
	const light_source_t *source = FindSource( entity->model, false );
	if( !source )
		return;

	const entity_state_t &state = entity->curstate;
	const color24 white = { 255, 255, 255 };
	float amount = 1.0f, scale = 1.0f;
	if( entity->model->type == mod_sprite )
	{
		const std::vector<float> &frames = source->sprite.frames;
		if( !frames.empty( ))
			amount = frames[bound( 0, (int)state.frame, (int)frames.size() - 1 )];
		if( state.scale > 0.0f )
			scale = state.scale;
	}

	if( state.rendermode != kRenderNormal )
		amount *= bound( 0.0f, state.renderamt / 255.0f, 1.0f );	// invisible ones give no light

	// attached sprites are drawn at the attachment
	Vector origin = entity->origin;
	if( entity->model->type == mod_sprite && state.aiment > 0 && state.body > 0 && state.body <= MAXSTUDIOATTACHMENTS )
	{
		if( const cl_entity_t *parent = GET_ENTITY( state.aiment ))
			origin = parent->attachment[state.body - 1];
	}
	// temporary entities have no number, their place in the pool is as good
	const int key = entity->index > 0 ? entity->index : 0x40000000 | (int)(( (uintptr_t)entity >> 4 ) & 0x3FFFFFFF );
	// an explosion: a sprite of a temporary entity
	if( source->light->blast && entity->index <= 0 )
		Blast_Start( origin, scale );
	AddSource( key, *source, origin, state.rendermode == kRenderNormal ? white : state.rendercolor, amount, scale );
}

static void AddBeam( int key, const light_source_t &source, const Vector &start, const Vector &end, const color24 &color, float amount )
{
	const float length = ( end - start ).Length();
	amount = sqrtf( amount );	// even dim beams are drawn quite bright
	amount *= Q_min(( end - start ).Length() / FULL_BEAM_LENGTH, 1.0f );	// a spark between two contacts is no lightning
	if( start == g_vecZero || end == g_vecZero )
		return;	// not known yet
	AddSource( key, source, end, color, amount, 1.0f, BEAM_IMPORTANCE );
	if( length > source.light->radius )
		AddSource( key + 1, source, ( start + end ) * 0.5f, color, amount, 1.0f, BEAM_IMPORTANCE );
}

void EffectLights_AddBeamEntity( const cl_entity_t *beam )
{
	if( !EffectLights_Enabled() || !beam->model || FBitSet( beam->curstate.effects, EF_NODRAW ))
		return;
	const light_source_t *source = FindSource( beam->model, true );
	if( !source )
		return;

	const auto position = []( int code, const Vector &fallback ) -> Vector
	{
		const cl_entity_t *entity = code ? GET_ENTITY( BEAMENT_ENTITY( code )) : nullptr;
		if( !entity )
			return fallback;
		const int attachment = BEAMENT_ATTACHMENT( code );
		return attachment > 0 && attachment <= MAXSTUDIOATTACHMENTS ? entity->attachment[attachment - 1] : entity->origin;
	};
	Vector start = beam->origin, end = beam->curstate.angles;
	const int type = beam->curstate.rendermode & 0x0F;
	if( type == BEAM_ENTPOINT || type == BEAM_ENTS )
	{
		start = position( beam->curstate.sequence, start );
		end = position( beam->curstate.skin, end );
	}
	AddBeam( 0x10000000 | beam->index << 1, *source, start, end, beam->curstate.rendercolor, bound( 0.0f, beam->curstate.renderamt / 255.0f, 1.0f ));
}

static void AddTemporaryBeams( void )
{
	const float time = GET_CLIENT_TIME();
	for( const BEAM *beam = gRenderfuncs.GetActiveBeams(); beam; beam = beam->next )
	{
		if( beam->type == TE_BEAMFOLLOW || ( beam->die < time && !FBitSet( beam->flags, FBEAM_FOREVER )))
			continue;
		const model_t *model = (const model_t *)gRenderfuncs.pfnGetModel( beam->modelIndex );
		const light_source_t *source = model ? FindSource( model, true ) : nullptr;
		if( !source )
			continue;

		// some effects use 0 - 1, others 0 - 255
		const float largest = Q_max( Q_max( beam->r, beam->g ), Q_max( beam->b, 1.0f ));
		const color24 color = { (byte)( beam->r / largest * 255.0f ), (byte)( beam->g / largest * 255.0f ), (byte)( beam->b / largest * 255.0f ) };
		float amount = beam->brightness > 1.0f ? Q_min( beam->brightness / 255.0f, 1.0f ) : beam->brightness;
		if( FBitSet( beam->flags, FBEAM_FADEOUT ))
			amount *= bound( 0.0f, 1.0f - beam->t, 1.0f );

		const int key = 0x20000000 | (int)(( (uintptr_t)beam >> 3 ) & 0x0FFFFFFF ) << 1;
		if( beam->type == TE_BEAMCYLINDER || beam->type == TE_BEAMTORUS || beam->type == TE_BEAMDISK )
			AddSource( key, *source, beam->source, color, amount, 1.0f );
		else
			AddBeam( key, *source, beam->source, beam->target, color, amount );
	}
}

static void AddEntityLights( void )
{
	const float time = GET_CLIENT_TIME();
	for( int i = 0; i < ENGINE_ELIGHTS; i++ )
	{
		const dlight_t *light = GET_ENTITY_LIGHT( i );
		if( light->die < time || light->radius <= 0.0f )
			continue;
		const int entity = BEAMENT_ENTITY( light->key );
		if( std::any_of( g_candidates.begin(), g_candidates.end(), [entity]( const candidate_t &other ) { return other.key == entity; }))
			continue;	// follows it without jumps
		AddLight( 0x30000000 | i, light->origin, light->radius, Vector( light->color.r, light->color.g, light->color.b ) * ENGINE_LIGHT_SCALE, false );
	}
}

// lights that the server has asked for are more exact than a guess from the sprite, but some
// of the old ones are too weak to replace it
static bool HasServerLight( const candidate_t &own )
{
	for( int i = MAX_ENGINE_DLIGHTS; i < FIRST_SLOT; i++ )
	{
		const CDynLight &light = tr.dlights[i];
		if( light.radius > 0.0f && light.die >= GET_CLIENT_TIME() && ( light.origin - own.origin ).Length() < MERGE_DISTANCE
			&& light.color.MaxCoord() * light.radius >= own.color.MaxCoord() * own.radius * 0.5f )
			return true;
	}
	return false;
}

void EffectLights_Update( void )
{
	if( g_updatedFrame == tr.realframecount )
		return;	// more views of the same frame
	g_updatedFrame = tr.realframecount;

	const size_t limit = EffectLights_Enabled() ? bound( 0, (int)r_effect_lights->value, MAX_EFFECT_DLIGHTS ) : 0;
	if( limit )
	{
		AddTemporaryBeams();
		AddEntityLights();
	}

	std::sort( g_candidates.begin(), g_candidates.end(), []( const candidate_t &a, const candidate_t &b ) { return a.score != b.score ? a.score > b.score : a.key < b.key; });
	std::vector<candidate_t> chosen;
	for( const candidate_t &light : g_candidates )
	{
		if( chosen.size() >= limit )
			break;
		const bool merged = std::any_of( chosen.begin(), chosen.end(), [&]( const candidate_t &other )
		{
			return other.key == light.key || ( other.origin - light.origin ).Length() < MERGE_DISTANCE;
		});
		if( !merged && !HasServerLight( light ))
			chosen.push_back( light );
	}
	g_candidates.clear();

	// the same effect keeps its slot, the light budget and the shadow cache remember it
	bool used[MAX_EFFECT_DLIGHTS] = {};
	std::vector<const candidate_t *> added;
	const auto setup = [&]( int slot, const candidate_t &light )
	{
		CDynLight *pl = &tr.dlights[FIRST_SLOT + slot];
		used[slot] = true;
		pl->key = light.key;
		R_SetupLightParams( pl, light.origin, g_vecZero, light.radius, 0.0f, LIGHT_OMNI, DLF_SOFT | ( light.shadows ? 0 : DLF_NOSHADOWS ));
		R_SetDlightColor( pl, light.color );
		R_SetDlightDie( pl, GET_CLIENT_TIME() + KEEP_TIME );
	};
	for( const candidate_t &light : chosen )
	{
		int slot = 0;
		while( slot < MAX_EFFECT_DLIGHTS && ( used[slot] || tr.dlights[FIRST_SLOT + slot].key != light.key ))
			slot++;
		if( slot < MAX_EFFECT_DLIGHTS )
			setup( slot, light );
		else
			added.push_back( &light );
	}
	for( int slot = 0, next = 0; slot < MAX_EFFECT_DLIGHTS; slot++ )
	{
		if( used[slot] )
			continue;
		CDynLight *pl = &tr.dlights[FIRST_SLOT + slot];
		if( pl->key || pl->radius )
			memset( pl, 0, sizeof( *pl ));
		if( next < (int)added.size( ))
			setup( slot, *added[next++] );
	}
}
