/*
 * Looks of entities and effects by name, see visuals.h
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "client.h"
#include "effects.h"
#include "entities/env_sprite.h"
#include "entities/beam.h"
#include "filesystem_utils.h"
#include "fx_flags.h"
#include "user_messages.h"
#include "entity_templates.h"
#include "visuals.h"

static const char *VISUALS_FILE = "templates/visuals.json";
CVisualSet g_visuals;
static config::ErrorList g_visualErrors;

static std::string RangeToText( const visual_range_t &range )
{
	return range.min == range.max ? va( "%g", range.min ) : va( "%g-%g", range.min, range.max );
}

static void Cmd_DumpVisuals_f( void )
{
	const char *filter = CMD_ARGC() > 1 ? CMD_ARGV( 1 ) : "";
	int count = 0;

	g_visuals.ForEach( [&]( const std::string &name, const visual_t &visual, bool fromFile, bool used )
	{
		if( Q_strnicmp( name.c_str(), filter, Q_strlen( filter )))
			return;
		count++;

		std::string text = name + ":" + ( fromFile ? " (file)" : "" ) + ( used ? "" : " not used by this map," );
		if( visual.Has( VISUAL_MODEL )) text += " \"" + visual.model + "\"";
		if( visual.Has( VISUAL_RENDERMODE )) text += std::string( " mode " ) + CVisualSet::RenderModeName( visual.rendermode );
		if( visual.Has( VISUAL_COLOR )) text += va( " color %d %d %d", visual.color[0], visual.color[1], visual.color[2] );
		if( visual.Has( VISUAL_ALPHA )) text += " alpha " + RangeToText( visual.alpha );
		if( visual.Has( VISUAL_RENDERFX )) text += std::string( " fx " ) + CVisualSet::RenderFxName( visual.renderfx );
		if( visual.Has( VISUAL_SCALE )) text += " scale " + RangeToText( visual.scale );
		if( visual.Has( VISUAL_FRAMERATE )) text += " framerate " + RangeToText( visual.framerate );
		if( visual.Has( VISUAL_WIDTH )) text += va( " width %d", visual.width );
		if( visual.Has( VISUAL_NOISE )) text += va( " noise %d", visual.noise );
		if( visual.Has( VISUAL_SCROLLRATE )) text += va( " scrollrate %d", visual.scrollrate );
		if( visual.Has( VISUAL_LIFE )) text += " life " + RangeToText( visual.life );
		if( visual.Has( VISUAL_RADIUS )) text += " radius " + RangeToText( visual.radius );
		if( visual.Has( VISUAL_DECAY )) text += va( " decay %g", visual.decay );
		ALERT( at_console, "%s\n", text.c_str( ));
	});
	ALERT( at_console, "dump_visuals: %d visuals, %d errors in the file\n", count, (int)g_visualErrors.Messages().size( ));
}

void Visuals_Init( void )
{
	g_engfuncs.pfnAddServerCommand( "dump_visuals", Cmd_DumpVisuals_f );
}

void Visuals_Load( void )
{
	g_visuals.Clear();
	g_visualErrors.Clear();

	std::vector<uint8_t> data;
	if( !fs::FileExists( VISUALS_FILE ) || !fs::LoadFileToBuffer( VISUALS_FILE, data ))
		return;

	g_visuals.Read( std::string_view( reinterpret_cast<const char *>( data.data( )), data.size( )), VISUALS_FILE, g_visualErrors );
	for( const std::string &message : g_visualErrors.Messages( ))
		ALERT( at_error, "%s\n", message.c_str( ));
}

const config::ErrorList &Visuals_Errors( void )
{
	return g_visualErrors;
}

void Visuals_PrecacheModel( const visual_t &visual )
{
	if( !visual.model.empty( ))
		PRECACHE_MODEL( visual.model.c_str( ));
}

void CBaseEntity::PrecacheVisual( const visual_default_t &standard )
{
	const std::string *name = EntityTemplates_Visual( EntityTemplates_Current(), standard.name );
	const visual_t *visual = g_visuals.Define( standard.name, standard.visual );
	if( name )
		visual = g_visuals.Define( *name, *visual );	// changes of a template are based on the usual look
	Visuals_PrecacheModel( *visual );
}

const visual_t *CBaseEntity::GetVisual( const visual_default_t &standard )
{
	if( const std::string *name = EntityTemplates_Visual( this, standard.name ))
	{
		if( const visual_t *visual = g_visuals.Find( *name ))
			return visual;
	}
	// not precached: an entity that was created while the game was running
	return g_visuals.Define( standard.name, standard.visual );
}

float Visual_Pick( const visual_range_t &range )
{
	return range.min == range.max ? range.min : RANDOM_FLOAT( range.min, range.max );
}

static int PickInt( const visual_range_t &range, int highest = 255 )
{
	return bound( 0, Q_rint( Visual_Pick( range )), highest );
}

static int ModelIndex( const visual_t *visual )
{
	return visual && !visual->model.empty() ? MODEL_INDEX( visual->model.c_str( )) : 0;
}

void ApplyVisual( CBaseEntity *entity, const visual_t *visual, int skip )
{
	if( !visual )
		return;

	entvars_t *pev = entity->pev;
	const int fields = visual->defined & ~skip;
	if( FBitSet( fields, VISUAL_MODEL ))
	{
		// the engine sets the size of the model
		const Vector mins = pev->mins, maxs = pev->maxs;
		SET_MODEL( entity->edict(), visual->model.c_str( ));
		if( mins != maxs || pev->solid == SOLID_NOT )
			UTIL_SetSize( pev, mins, maxs );
	}
	if( FBitSet( fields, VISUAL_RENDERMODE )) pev->rendermode = visual->rendermode;
	if( FBitSet( fields, VISUAL_COLOR )) pev->rendercolor = Vector( visual->color[0], visual->color[1], visual->color[2] );
	if( FBitSet( fields, VISUAL_ALPHA )) pev->renderamt = PickInt( visual->alpha );
	if( FBitSet( fields, VISUAL_RENDERFX )) pev->renderfx = visual->renderfx;
	if( FBitSet( fields, VISUAL_SCALE )) pev->scale = Visual_Pick( visual->scale );
	if( FBitSet( fields, VISUAL_FRAMERATE )) pev->framerate = Visual_Pick( visual->framerate );
}

CSprite *CreateSpriteFromVisual( const visual_t *visual, const Vector &origin )
{
	if( !ModelIndex( visual ))
		return nullptr;

	CSprite *sprite = CSprite::SpriteCreate( visual->model.c_str(), origin, visual->framerate.max > 0.0f );
	if( sprite )
		ApplyVisual( sprite, visual, VISUAL_MODEL );
	return sprite;
}

CBeam *CreateBeamFromVisual( const visual_t *visual )
{
	if( !ModelIndex( visual ))
		return nullptr;

	CBeam *beam = CBeam::BeamCreate( visual->model.c_str(), visual->width );
	if( !beam )
		return nullptr;
	if( visual->Has( VISUAL_COLOR )) beam->SetColor( visual->color[0], visual->color[1], visual->color[2] );
	if( visual->Has( VISUAL_ALPHA )) beam->SetBrightness( PickInt( visual->alpha ));
	beam->SetNoise( visual->noise );
	beam->SetScrollRate( visual->scrollrate );
	beam->SetFlags( visual->beamflags );
	return beam;
}

static void WriteVector( const Vector &v )
{
	WRITE_COORD( v.x );
	WRITE_COORD( v.y );
	WRITE_COORD( v.z );
}

static void WriteColor( const visual_t *visual )
{
	WRITE_BYTE( visual->color[0] );
	WRITE_BYTE( visual->color[1] );
	WRITE_BYTE( visual->color[2] );
}

static void WriteLook( const visual_t *visual )
{
	WRITE_BYTE( visual->rendermode );
	WriteColor( visual );
	WRITE_BYTE( PickInt( visual->alpha ));
	WRITE_BYTE( visual->renderfx );
	WRITE_SHORT( Q_rint( Visual_Pick( visual->scale ) * VISUAL_FX_UNIT ));
	WRITE_SHORT( Q_rint( Visual_Pick( visual->framerate ) * VISUAL_FX_UNIT ));
}

void SendVisualSprite( const Vector &origin, const visual_t *visual )
{
	const int model = ModelIndex( visual );
	if( !model )
		return;

	MESSAGE_BEGIN( MSG_PVS, gmsgVisualFx, origin );
		WRITE_BYTE( VISUAL_FX_SPRITE );
		WriteVector( origin );
		WRITE_SHORT( model );
		WriteLook( visual );
		WRITE_BYTE( PickInt( { visual->life.min * 10.0f, visual->life.max * 10.0f } ));
	MESSAGE_END();
}

void SendVisualRisingSprite( const Vector &origin, const visual_t *visual, const Vector &velocity, float fadeTime )
{
	const int model = ModelIndex( visual );
	if( !model )
		return;

	MESSAGE_BEGIN( MSG_PVS, gmsgVisualFx, origin );
		WRITE_BYTE( VISUAL_FX_RISE );
		WriteVector( origin );
		WRITE_SHORT( model );
		WriteLook( visual );
		WRITE_BYTE( PickInt( { visual->life.min * 10.0f, visual->life.max * 10.0f } ));
		WriteVector( velocity );
		WRITE_BYTE( bound( 0, (int)( fadeTime * 10.0f ), 255 ));
	MESSAGE_END();
}

void SendVisualSpray( const Vector &origin, const Vector &direction, const visual_t *visual, int count, int speed, int noise )
{
	const int model = ModelIndex( visual );
	if( !model )
		return;

	MESSAGE_BEGIN( MSG_PVS, gmsgVisualFx, origin );
		WRITE_BYTE( VISUAL_FX_SPRAY );
		WriteVector( origin );
		WRITE_SHORT( model );
		WriteLook( visual );
		WriteVector( direction );
		WRITE_BYTE( count );
		WRITE_BYTE( speed );
		WRITE_BYTE( noise );
	MESSAGE_END();
}

void SendVisualLight( const Vector &origin, const visual_t *visual )
{
	const int radius = visual ? PickInt( { visual->radius.min * 0.1f, visual->radius.max * 0.1f } ) : 0;
	if( radius <= 0 )
		return;

	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, origin );
		WRITE_BYTE( TE_DLIGHT );
		WriteVector( origin );
		WRITE_BYTE( radius );
		WriteColor( visual );
		WRITE_BYTE( PickInt( { visual->life.min * 10.0f, visual->life.max * 10.0f } ));
		WRITE_BYTE( bound( 0, Q_rint( visual->decay * 0.1f ), 255 ));
	MESSAGE_END();
}

void SendVisualElight( int entity, const Vector &origin, float radius, const visual_t *visual )
{
	if( !visual )
		return;

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
		WRITE_BYTE( TE_ELIGHT );
		WRITE_LONG( entity );
		WriteVector( origin );
		WRITE_COORD( radius );
		WriteColor( visual );
		WRITE_BYTE( PickInt( { visual->life.min * 10.0f, visual->life.max * 10.0f } ));
		WRITE_COORD( visual->decay );
	MESSAGE_END();
}

static void WriteBeamLook( const visual_t *visual, int model )
{
	WRITE_SHORT( model );
	WRITE_BYTE( 0 );
	WRITE_BYTE( PickInt( visual->framerate ));
	WRITE_BYTE( PickInt( { visual->life.min * 10.0f, visual->life.max * 10.0f } ));
	WRITE_BYTE( visual->width );
	WRITE_BYTE( visual->noise );
	WriteColor( visual );
	WRITE_BYTE( PickInt( visual->alpha ));
	WRITE_BYTE( visual->scrollrate );
}

void SendVisualBeamEnts( int start, int end, const visual_t *visual )
{
	const int model = ModelIndex( visual );
	if( !model )
		return;

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
		WRITE_BYTE( TE_BEAMENTS );
		WRITE_LONG( start );
		WRITE_LONG( end );
		WriteBeamLook( visual, model );
	MESSAGE_END();
}

void SendVisualBeamToPoint( CBaseEntity *start, const Vector &end, const visual_t *visual, int attachment )
{
	const int model = ModelIndex( visual );
	if( !model )
		return;

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
		WRITE_BYTE( TE_BEAMENTPOINT );
		WRITE_LONG( BEAMENT_INDEX( start->entindex(), attachment ));
		WriteVector( end );
		WriteBeamLook( visual, model );
	MESSAGE_END();
}

void SendVisualSmoke( const Vector &origin, const visual_t *visual )
{
	const int model = ModelIndex( visual );
	if( !model )
		return;

	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, origin );
		WRITE_BYTE( TE_SMOKE );
		WriteVector( origin );
		WRITE_SHORT( model );
		WRITE_BYTE( PickInt( { visual->scale.min * 10.0f, visual->scale.max * 10.0f } ));
		WRITE_BYTE( PickInt( visual->framerate ));
	MESSAGE_END();
}

void SendVisualWave( const Vector &origin, float radius, const visual_t *visual )
{
	const int model = ModelIndex( visual );
	if( !model )
		return;

	static const int types[] = { TE_BEAMCYLINDER, TE_BEAMTORUS, TE_BEAMDISK };
	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, origin );
		WRITE_BYTE( types[visual->wave] );
		WriteVector( origin );
		WriteVector( origin + Vector( 0.0f, 0.0f, radius ));
		WRITE_SHORT( model );
		WRITE_BYTE( 0 );
		WRITE_BYTE( PickInt( visual->framerate ));
		WRITE_BYTE( PickInt( { visual->life.min * 10.0f, visual->life.max * 10.0f } ));
		WRITE_BYTE( visual->width );
		WRITE_BYTE( visual->noise );
		WriteColor( visual );
		WRITE_BYTE( PickInt( visual->alpha ));
		WRITE_BYTE( visual->scrollrate );
	MESSAGE_END();
}

void SendVisualTrail( CBaseEntity *entity, int attachment, const visual_t *visual )
{
	const int model = ModelIndex( visual );
	if( !model )
		return;

	MESSAGE_BEGIN( MSG_ALL, SVC_TEMPENTITY );
		WRITE_BYTE( TE_BEAMFOLLOW );
		WRITE_LONG( BEAMENT_INDEX( entity->entindex(), attachment ));
		WRITE_SHORT( model );
		WRITE_BYTE( PickInt( { visual->life.min * 10.0f, visual->life.max * 10.0f } ));
		WRITE_BYTE( visual->width );
		WriteColor( visual );
		WRITE_BYTE( PickInt( visual->alpha ));
	MESSAGE_END();
}
