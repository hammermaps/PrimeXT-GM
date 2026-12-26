/*
warpball.cpp - teleport effects by name, from templates/warpball.json
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "warpball.h"
#include "visuals.h"
#include "soundent.h"
#include "filesystem_utils.h"
#include "entities/beam.h"
#include "entities/env_sprite.h"

static const char *WARPBALL_FILE = "templates/warpball.json";
static CWarpballSet g_warpballs;

static void Cmd_DumpWarpballs_f( void )
{
	for( const auto &[name, warpball] : g_warpballs.Templates( ))
	{
		ALERT( at_console, "%s: sprites \"%s\" \"%s\", sounds \"%s\" \"%s\", beams %g-%g radius %d, delay %g\n", name.c_str(),
			warpball.sprites[0].model.c_str(), warpball.sprites[1].model.c_str(), warpball.sounds[0].sample.c_str(), warpball.sounds[1].sample.c_str(),
			warpball.beamCount.min, warpball.beamCount.max, warpball.beamRadius, warpball.spawnDelay );
	}
	ALERT( at_console, "dump_warpballs: %d templates\n", (int)g_warpballs.Templates().size( ));
}

void Warpballs_Init( void )
{
	g_engfuncs.pfnAddServerCommand( "dump_warpballs", Cmd_DumpWarpballs_f );
}

void Warpballs_Load( void )
{
	g_warpballs.Clear();

	std::vector<uint8_t> data;
	if( !fs::FileExists( WARPBALL_FILE ) || !fs::LoadFileToBuffer( WARPBALL_FILE, data ))
		return;

	config::ErrorList errors;
	g_warpballs.Read( std::string_view( reinterpret_cast<const char *>( data.data( )), data.size( )), WARPBALL_FILE, errors );
	for( const std::string &message : errors.Messages( ))
		ALERT( at_error, "%s\n", message.c_str( ));
}

const warpball_t *Warpballs_Find( string_t name, const char *className )
{
	return FStringNull( name ) ? NULL : g_warpballs.Find( STRING( name ), className ? className : "" );
}

void Warpballs_Precache( const warpball_t &warpball )
{
	for( const visual_t *visual : { &warpball.sprites[0], &warpball.sprites[1], &warpball.beam } )
		Visuals_PrecacheModel( *visual );
	for( const warpball_sound_t &sound : warpball.sounds )
	{
		if( !sound.sample.empty( ))
			UTIL_PrecacheSound( sound.sample.c_str( ));
	}
}

static void DrawBeams( const warpball_t &warpball, const Vector &origin )
{
	const int count = Q_rint( Visual_Pick( warpball.beamCount ));
	int drawn = 0;
	// in the open many directions hit nothing
	for( int i = 0; i < count * 3 && drawn < count; i++ )
	{
		const Vector dir = Vector( RANDOM_FLOAT( -1, 1 ), RANDOM_FLOAT( -1, 1 ), RANDOM_FLOAT( -1, 1 )).Normalize();
		TraceResult tr;
		UTIL_TraceLine( origin, origin + dir * warpball.beamRadius, ignore_monsters, NULL, &tr );
		if( tr.flFraction == 1.0f )
			continue;

		CBeam *pBeam = CreateBeamFromVisual( &warpball.beam );
		if( !pBeam )
			return;
		pBeam->PointsInit( origin, tr.vecEndPos );
		pBeam->pev->spawnflags |= SF_BEAM_TEMPORARY;	// not in saved games
		pBeam->SetThink( &CBeam::SUB_Remove );
		pBeam->pev->nextthink = gpGlobals->time + Q_max( Visual_Pick( warpball.beam.life ), 0.1f );
		drawn++;
	}
}

void Warpballs_Play( const warpball_t &warpball, const Vector &origin, CBaseEntity *pSoundEntity )
{
	for( const warpball_sound_t &sound : warpball.sounds )
	{
		if( !sound.sample.empty( ))
			UTIL_EmitAmbientSound( pSoundEntity->edict(), origin, sound.sample.c_str(), Visual_Pick( sound.volume ), sound.attenuation, 0, Q_rint( Visual_Pick( sound.pitch )));
	}
	for( const visual_t &visual : warpball.sprites )
	{
		if( CSprite *pSprite = CreateSpriteFromVisual( &visual, origin ))
			pSprite->AnimateAndDie( Q_max( Visual_Pick( visual.framerate ), 1.0f ));
	}
	if( warpball.beam.Has( VISUAL_MODEL ))
		DrawBeams( warpball, origin );
	if( warpball.light.Has( VISUAL_COLOR ))
		SendVisualLight( origin, &warpball.light );
	if( warpball.shake.amplitude > 0.0f && warpball.shake.radius > 0.0f && warpball.shake.duration > 0.0f )
		UTIL_ScreenShake( origin, warpball.shake.amplitude, warpball.shake.frequency, warpball.shake.duration, warpball.shake.radius );
	if( warpball.aiSound.type && warpball.aiSound.radius > 0 )
		CSoundEnt::InsertSound( warpball.aiSound.type, origin, warpball.aiSound.radius, warpball.aiSound.duration );
}
