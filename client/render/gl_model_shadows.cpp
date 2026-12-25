/*
gl_model_shadows.cpp - shadows of moving objects in the light of the map
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "hud.h"
#include "gl_local.h"
#include "profiler.h"
#include "gl_studio.h"
#include "gl_shader.h"
#include "gl_cvars.h"
#include "gl_framebuffer.h"
#include "gl_gpu_timer.h"
#include "gl_debug.h"
#include "world_scene.h"
#include "gl_model_shadows.h"
#include "event_api.h"
#include "pm_defs.h"
#include <algorithm>
#include <stdint.h>
#include <string.h>

/*
The lightmap knows nothing about objects that move. Each of the closest ones is
drawn into a tile of a small atlas, seen from its main light. Then a box along
the light darkens the surfaces of the world behind the object by the part of the
direct light in all light.
*/

#define ATLAS_SIZE		1024
#define ATLAS_TILES		4	// per side
#define MAX_MODEL_SHADOWS	( ATLAS_TILES * ATLAS_TILES )
#define MAX_CANDIDATES		256
#define SHADOW_LENGTH		384.0f	// behind this distance to the ground nothing is seen
#define LIGHT_INTERVAL		0.1f
#define LAMP_SHARE		0.8f	// the rest is taken as light from all around

struct model_shadow_t
{
	const cl_entity_t	*entity;	// NULL if the tile is free
	const model_t	*model;
	int		usedFrame;
	uint32_t	drawn;		// hash of the state in the atlas
	float		lightTime;
	Vector		lightPoint;
	Vector		targetDir;
	Vector		dir;		// to the light
	float		targetDirect, targetAmbient;
	float		direct, ambient;
	Vector		center;
	float		radius;
	float		length;		// of the shadow, from the center
	float		fade;
};

struct candidate_t
{
	cl_entity_t	*entity;
	Vector		center;
	float		radius;
	float		distance;
};

static model_shadow_t	s_shadows[MAX_MODEL_SHADOWS];
static CFrameBuffer	s_atlas;
static word		s_shader;
static bool		s_visible;	// at least one shadow in this frame

static uint32_t HashBytes( uint32_t hash, const void *data, size_t size )
{
	const byte *bytes = (const byte *)data;
	for( size_t i = 0; i < size; i++ )
		hash = ( hash ^ bytes[i] ) * 16777619u;
	return hash;
}

template<class T> static void HashValue( uint32_t &hash, const T &value )
{
	hash = HashBytes( hash, &value, sizeof( value ));
}

static bool IsMovableBrush( const cl_entity_t *ent )
{
	return ent->model->type == mod_brush && ( ent->curstate.movetype == MOVETYPE_PUSHSTEP || ent->curstate.movetype == MOVETYPE_PHYSIC );
}

static bool CastsShadow( cl_entity_t *ent )
{
	if( !ent->model || FBitSet( ent->curstate.effects, EF_NOSHADOW|EF_NODRAW ) || FBitSet( ent->curstate.iuser1, CF_STATIC_ENTITY ))
		return false;
	if( ent->model->type != mod_studio && !IsMovableBrush( ent ))
		return false;
	if( ent->index == gEngfuncs.GetLocalPlayer()->index && !CVAR_TO_BOOL( r_renderplayershadow ))
		return false;
	return R_OpaqueEntity( ent );
}

static float Luminance( const Vector &color )
{
	return DotProduct( color, Vector( 0.2126f, 0.7152f, 0.0722f ));
}

static void GetBounds( cl_entity_t *ent, Vector &center, float &radius )
{
	if( ent->model->type == mod_studio )
	{
		Vector bounds[2];
		// the own model isn't part of the first person view, nobody updates its box
		if( UTIL_IsLocal( ent->index ) || !R_StudioGetBounds( ent, bounds ))
		{
			const Vector edge( 6.0f, 6.0f, 6.0f );	// arms and head leave the box
			bounds[0] = ent->origin + ent->model->mins - edge;
			bounds[1] = ent->origin + ent->model->maxs + edge;
		}
		center = ( bounds[0] + bounds[1] ) * 0.5f;
		radius = ( bounds[1] - bounds[0] ).Length() * 0.5f;
		return;
	}
	center = matrix4x4( ent->origin, ent->angles ).VectorTransform(( ent->model->mins + ent->model->maxs ) * 0.5f );
	radius = ( ent->model->maxs - ent->model->mins ).Length() * 0.5f;
}

static void LightAxes( const Vector &dir, Vector &right, Vector &up )
{
	const Vector help = fabs( dir.z ) > 0.9f ? Vector( 1.0f, 0.0f, 0.0f ) : Vector( 0.0f, 0.0f, 1.0f );
	right = CrossProduct( help, dir ).Normalize();
	up = CrossProduct( dir, right );
}

static void UpdateLight( model_shadow_t &shadow, bool reset )
{
	const float age = tr.time - shadow.lightTime;
	if( reset || age < 0.0f || age >= LIGHT_INTERVAL )
	{
		const bool moved = reset || ( shadow.center - shadow.lightPoint ).LengthSqr() > 1.0f;
		// lamps can be switched, so resting objects are updated too, but less often
		if( moved || age < 0.0f || age >= LIGHT_INTERVAL * 5.0f )
		{
			mstudiolight_t light;
			memset( &light, 0, sizeof( light ));
			R_LightForStudio( shadow.center, &light, false );
			R_FinishStudioLight( &light );
			float sides[6];
			for( int i = 0; i < 6; i++ )
				sides[i] = Luminance( light.ambient[i] );

			// the probes hold the light of the lamps too, it is the difference between opposite sides
			const Vector lamps( sides[0] - sides[1], sides[2] - sides[3], sides[4] - sides[5] );
			const Vector sum = light.normal * Luminance( light.direct ) + lamps * LAMP_SHARE;
			const float total = Luminance( light.direct ) * Q_max( light.normal.z, 0.0f ) + sides[4];

			// flat light would make endless shadows
			Vector dir = sum;
			dir.z = Q_max( dir.z, dir.Length2D() * 0.6f + 0.0001f );
			shadow.targetDir = dir.Normalize();
			shadow.targetDirect = Q_min( sum.Length(), total * 0.85f / shadow.targetDir.z );
			shadow.targetAmbient = total - shadow.targetDirect * shadow.targetDir.z;
			shadow.lightPoint = shadow.center;
			shadow.lightTime = tr.time;
		}
	}

	const float blend = reset ? 1.0f : 1.0f - expf( -8.0f * Q_max( tr.saved_frametime, 0.0f ));
	shadow.direct += ( shadow.targetDirect - shadow.direct ) * blend;
	shadow.ambient += ( shadow.targetAmbient - shadow.ambient ) * blend;
	if( reset || DotProduct( shadow.dir, shadow.targetDir ) > 0.99999f )
		shadow.dir = shadow.targetDir;	// the tile of a resting object can be kept
	else shadow.dir = ( shadow.dir + ( shadow.targetDir - shadow.dir ) * blend ).Normalize();
}

// the shadow ends at the ground, it must not appear in the floor below
static void UpdateLength( model_shadow_t &shadow )
{
	pmtrace_t trace;
	Vector start = shadow.center, end = shadow.center - shadow.dir * SHADOW_LENGTH;
	gEngfuncs.pEventAPI->EV_SetTraceHull( 2 );
	gEngfuncs.pEventAPI->EV_PlayerTrace( start, end, PM_WORLD_ONLY, -1, &trace );

	if( trace.startsolid || trace.allsolid )
	{
		shadow.length = shadow.radius + 24.0f;
		return;
	}
	const float distance = trace.fraction * SHADOW_LENGTH;
	shadow.length = distance + shadow.radius;
	const float slope = DotProduct( trace.plane.normal, shadow.dir );
	if( trace.fraction < 1.0f && slope > 0.1f )
	{
		// the edge of the shadow is farther away on a slanted plane
		const float side = sqrtf( Q_max( 1.0f - slope * slope, 0.0f )) / slope;
		shadow.length = distance + Q_min( side, 2.0f ) * shadow.radius + 24.0f;
	}
}

static uint32_t HashCaster( const model_shadow_t &shadow, cl_entity_t *ent )
{
	uint32_t hash = 2166136261u;
	HashValue( hash, shadow.model );
	hash = HashBytes( hash, &shadow.dir[0], sizeof( float ) * 3 );
	hash = HashBytes( hash, &shadow.center[0], sizeof( float ) * 3 );
	HashValue( hash, shadow.radius );
	hash = HashBytes( hash, &ent->angles[0], sizeof( float ) * 3 );
	HashValue( hash, ent->curstate.body );
	HashValue( hash, ent->curstate.skin );
	HashValue( hash, ent->curstate.frame );
	HashValue( hash, ent->curstate.sequence );
	if( ent->model->type == mod_studio && R_StudioIsAnimated( ent ))
		HashValue( hash, tr.time );
	return hash;
}

// bit 0 - 2 of the index of a corner: maximum on the axis x, y, z
static void DrawBox( const Vector corners[8] )
{
	static const byte sides[6][4] = {{ 0, 2, 3, 1 }, { 4, 5, 7, 6 }, { 0, 1, 5, 4 }, { 2, 6, 7, 3 }, { 0, 4, 6, 2 }, { 1, 3, 7, 5 }};
	pglBegin( GL_QUADS );
	for( const auto &side : sides )
	{
		for( byte corner : side )
			pglVertex3fv( corners[corner] );
	}
	pglEnd();
}

static void DrawBrushBox( const cl_entity_t *ent )
{
	const matrix4x4 transform( ent->origin, ent->angles );
	Vector corners[8];
	for( int i = 0; i < 8; i++ )
	{
		corners[i] = transform.VectorTransform( Vector( ( i & 1 ) ? ent->model->maxs.x : ent->model->mins.x,
			( i & 2 ) ? ent->model->maxs.y : ent->model->mins.y, ( i & 4 ) ? ent->model->maxs.z : ent->model->mins.z ));
	}

	GL_BindShader( NULL );
	// brushes receive shadows like the world, with the sides that face the light they would darken themselves
	GL_Cull( GL_FRONT );
	DrawBox( corners );
}

static void DrawTile( const model_shadow_t &shadow, cl_entity_t *ent, int tile )
{
	const int size = ATLAS_SIZE / ATLAS_TILES;
	RI->params = RP_SHADOWVIEW;
	RI->view.port = CViewport(( tile % ATLAS_TILES ) * size, ( tile / ATLAS_TILES ) * size, size, size );
	RI->glstate.viewport = RI->view.port;

	Vector right, up;
	LightAxes( shadow.dir, right, up );
	const float scale = 1.0f / shadow.radius;
	const Vector rows[3] = { right * scale, up * scale, shadow.dir * -scale };
	float projection[16];
	for( int i = 0; i < 3; i++ )
	{
		projection[0 + i] = rows[i].x;
		projection[4 + i] = rows[i].y;
		projection[8 + i] = rows[i].z;
		projection[12 + i] = -DotProduct( rows[i], shadow.center );
	}
	projection[3] = projection[7] = projection[11] = 0.0f;
	projection[15] = 1.0f;

	RI->view.origin = shadow.center + shadow.dir * shadow.radius;
	RI->view.worldMatrix.Identity();
	RI->view.projectionMatrix = matrix4x4( projection );
	RI->view.worldProjectionMatrix = RI->view.projectionMatrix;
	RI->view.worldProjectionMatrix.CopyToArray( RI->glstate.modelviewProjectionMatrix );
	RI->view.projectionMatrix.CopyToArray( RI->glstate.projectionMatrix );
	RI->view.worldMatrix.CopyToArray( RI->glstate.modelviewMatrix );
	RI->view.frustum.InitProjectionFromMatrix( RI->view.worldProjectionMatrix );

	R_SetupGLstate();
	pglEnable( GL_SCISSOR_TEST );
	pglScissor( RI->view.port[0], RI->view.port[1], size, size );
	GL_DepthMask( GL_TRUE );
	pglClear( GL_DEPTH_BUFFER_BIT );

	// a free edge keeps the filter from reading the next tile
	pglScissor( RI->view.port[0] + 1, RI->view.port[1] + 1, size - 2, size - 2 );
	GL_DepthRange( 0.0001f, 1.0f );
	pglEnable( GL_DEPTH_TEST );
	GL_AlphaTest( GL_FALSE );
	GL_Blend( GL_FALSE );
	GL_Cull( GL_NONE );

	RI->currententity = ent;
	RI->currentmodel = ent->model;
	if( ent->model->type == mod_studio )
	{
		R_AddStudioToDrawList( ent );
		R_RenderShadowStudioList();
	}
	else DrawBrushBox( ent );

	pglDisable( GL_SCISSOR_TEST );
	GL_DepthRange( gldepthmin, gldepthmax );
	GL_Cull( GL_FRONT );
}

static int FindTile( const candidate_t &candidate )
{
	int free = -1;
	for( int i = 0; i < MAX_MODEL_SHADOWS; i++ )
	{
		if( s_shadows[i].entity == candidate.entity && s_shadows[i].model == candidate.entity->model )
			return i;
		if( s_shadows[i].usedFrame != tr.realframecount && ( free < 0 || s_shadows[i].usedFrame < s_shadows[free].usedFrame ))
			free = i;
	}
	return free;
}

void R_UpdateModelShadows( void )
{
	if( !RP_NORMALPASS( ))
		return;
	s_visible = false;

	const int limit = bound( 0, (int)r_model_shadows->value, MAX_MODEL_SHADOWS );
	if( !limit || !CVAR_TO_BOOL( r_shadows ) || !s_shader || R_FullBright() || !worldmodel )
		return;

	if( !s_atlas.Active( ))
	{
		const GLuint oldFBO = glState.frameBuffer;
		s_atlas.Init( FBO_DEPTH, ATLAS_SIZE, ATLAS_SIZE );
		GL_BindFBO( oldFBO );
		for( model_shadow_t &shadow : s_shadows )
			shadow.drawn = 0;
		if( !s_atlas.Active( ))
			return;
	}

	ZoneScoped;
	GL_DEBUG_SCOPE();
	const float range = Q_max( r_model_shadows_dist->value, 64.0f );
	static candidate_t candidates[MAX_CANDIDATES];
	int count = 0;
	for( int i = 0; i < tr.num_draw_entities && count < MAX_CANDIDATES; i++ )
	{
		cl_entity_t *ent = tr.draw_entities[i];
		if( !CastsShadow( ent ) || ( ent->origin - GetVieworg( )).LengthSqr() > ( range + 512.0f ) * ( range + 512.0f ))
			continue;

		candidate_t &candidate = candidates[count];
		candidate.entity = ent;
		GetBounds( ent, candidate.center, candidate.radius );
		if( candidate.radius < 6.0f || candidate.radius > 512.0f )
			continue;
		candidate.distance = Q_max(( candidate.center - GetVieworg( )).Length() - candidate.radius, 0.0f );
		// the shadow can be in sight while the object is not
		const float reach = candidate.radius * 2.0f + 64.0f;
		if( candidate.distance >= range || R_CullSphere( candidate.center - Vector( 0.0f, 0.0f, candidate.radius ), reach ))
			continue;
		count++;
	}
	if( !count )
		return;
	std::sort( candidates, candidates + count, []( const candidate_t &a, const candidate_t &b ) { return a.distance < b.distance; });

	// the farthest ones fade before they lose their place
	const float full = count > limit ? Q_min( candidates[limit].distance, range ) : range;
	const int used = Q_min( count, limit );
	for( int i = 0; i < used; i++ )	// keep the tiles of the objects that stay
	{
		for( model_shadow_t &shadow : s_shadows )
		{
			if( shadow.entity == candidates[i].entity && shadow.model == candidates[i].entity->model )
				shadow.usedFrame = tr.realframecount;
		}
	}

	bool pushed = false;
	GLuint oldFBO = 0;
	for( int i = 0; i < used; i++ )
	{
		const int tile = FindTile( candidates[i] );
		if( tile < 0 )
			break;

		cl_entity_t *ent = candidates[i].entity;
		model_shadow_t &shadow = s_shadows[tile];
		const bool reset = shadow.entity != ent || shadow.model != ent->model || ( shadow.center - candidates[i].center ).LengthSqr() > 128.0f * 128.0f;
		if( reset )
			shadow.drawn = 0;
		shadow.entity = ent;
		shadow.model = ent->model;
		shadow.usedFrame = tr.realframecount;
		shadow.center = candidates[i].center;
		shadow.radius = candidates[i].radius;
		UpdateLight( shadow, reset );
		shadow.fade = bound( 0.0f, ( full - candidates[i].distance ) / ( full * 0.25f + 1.0f ), 1.0f );
		if( shadow.direct + shadow.ambient <= 0.004f )
			shadow.fade = 0.0f;	// it's dark anyway
		if( shadow.fade <= 0.0f )
			continue;
		UpdateLength( shadow );
		s_visible = true;

		const uint32_t hash = HashCaster( shadow, ent );
		if( hash == shadow.drawn )
			continue;
		shadow.drawn = hash;

		if( !pushed )
		{
			pushed = true;
			oldFBO = glState.frameBuffer;
			R_PushRefState();
			s_atlas.Bind();
		}
		else R_ResetRefState();
		DrawTile( shadow, ent, tile );
	}

	if( pushed )
	{
		R_PopRefState();
		GL_BindFBO( oldFBO );
		GL_BindShader( NULL );
	}
}

static void DrawVolume( const model_shadow_t &shadow, int tile )
{
	Vector right, up;
	LightAxes( shadow.dir, right, up );

	const Vector forward = GetVForward();
	const float params[6][4] = {
		{ shadow.center.x, shadow.center.y, shadow.center.z, shadow.radius },
		{ right.x, right.y, right.z, float( tile % ATLAS_TILES ) / ATLAS_TILES },
		{ up.x, up.y, up.z, float( tile / ATLAS_TILES ) / ATLAS_TILES },
		{ shadow.dir.x, shadow.dir.y, shadow.dir.z, shadow.length },
		{ forward.x, forward.y, forward.z, 1.0f / ATLAS_TILES },
		{ shadow.direct, Q_max( shadow.ambient, 0.001f ), shadow.fade, 1.0f / ATLAS_SIZE },
	};

	glsl_program_t *shader = RI->currentshader;
	for( int i = 0; i < shader->numUniforms; i++ )
	{
		uniform_t *u = &shader->uniforms[i];
		switch( u->type )
		{
		case UT_DEPTHMAP:
			u->SetValue( tr.screen_depth.ToInt( ));
			break;
		case UT_SHADOWMAP:
			u->SetValue( s_atlas.GetTexture().ToInt( ));
			break;
		case UT_ZFAR:
			u->SetValue( RI->view.farClip );
			break;
		case UT_SCREENSIZEINV:
			u->SetValue( 1.0f / (float)glState.width, 1.0f / (float)glState.height );
			break;
		case UT_VIEWORIGIN:
			u->SetValue( GetVieworg().x, GetVieworg().y, GetVieworg().z );
			break;
		case UT_MODELSHADOW:
			u->SetValue( &params[0][0], 6 );
			break;
		default:
			ALERT( at_error, "%s: unhandled uniform %s\n", shader->name, u->name );
			break;
		}
	}

	// only the sides that face away are drawn, the viewer may stand inside
	Vector corners[8];
	for( int i = 0; i < 8; i++ )
	{
		corners[i] = shadow.center + right * (( i & 1 ) ? shadow.radius : -shadow.radius ) + up * (( i & 2 ) ? shadow.radius : -shadow.radius )
			+ shadow.dir * (( i & 4 ) ? shadow.radius : -shadow.length );
	}
	DrawBox( corners );
}

void R_DrawModelShadows( void )
{
	if( !s_visible || !RP_NORMALPASS( ))
		return;

	CGpuTimerScope gpuTimer( "model shadows" );
	GL_DEBUG_SCOPE();
	GL_CleanupDrawState();
	World_CaptureScreencopy( 0, 0, glState.width, glState.height, false, true );

	pglDisable( GL_DEPTH_TEST );
	GL_DepthMask( GL_FALSE );
	GL_AlphaTest( GL_FALSE );
	GL_Blend( GL_TRUE );
	pglBlendFunc( GL_ZERO, GL_SRC_COLOR );
	GL_Cull( GL_FRONT );
	GL_BindShader( &glsl_programs[s_shader] );

	for( int i = 0; i < MAX_MODEL_SHADOWS; i++ )
	{
		if( s_shadows[i].usedFrame == tr.realframecount && s_shadows[i].fade > 0.0f )
			DrawVolume( s_shadows[i], i );
	}

	GL_CleanupDrawState();
	GL_Cull( GL_FRONT );
	GL_Blend( GL_FALSE );
	GL_DepthMask( GL_TRUE );
	pglEnable( GL_DEPTH_TEST );
}

void R_InitModelShadows( void )
{
	s_shader = GL_FindShader( "forward/model_shadow", "forward/model_shadow", "forward/model_shadow" );
}

void R_FreeModelShadows( void )
{
	s_atlas.Free();
	memset( s_shadows, 0, sizeof( s_shadows ));
	s_visible = false;
}
