/*
visual_set.h - named looks of sprites, models, beams and lights, changeable by a JSON file
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later

The names and the format of the file are those of halflife-featureful.
*/

#pragma once
#include <algorithm>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include "config_file.h"
#include "sound_scripts.h"

enum visual_field_t
{
	VISUAL_MODEL		= 1 << 0,
	VISUAL_RENDERMODE	= 1 << 1,
	VISUAL_COLOR		= 1 << 2,
	VISUAL_ALPHA		= 1 << 3,
	VISUAL_RENDERFX		= 1 << 4,
	VISUAL_SCALE		= 1 << 5,
	VISUAL_FRAMERATE	= 1 << 6,
	VISUAL_WIDTH		= 1 << 7,
	VISUAL_NOISE		= 1 << 8,
	VISUAL_SCROLLRATE	= 1 << 9,
	VISUAL_LIFE		= 1 << 10,
	VISUAL_RADIUS		= 1 << 11,
	VISUAL_BEAMFLAGS	= 1 << 12,
	VISUAL_DECAY		= 1 << 13,
	VISUAL_WAVE		= 1 << 14,
};

enum visual_wave_t { VISUAL_WAVE_CYLINDER = 0, VISUAL_WAVE_TORUS, VISUAL_WAVE_DISK };

using visual_range_t = sound_range_t;	// two floats, equal if it is no range

struct visual_t
{
	int		defined = 0;	// VISUAL_* that have a value
	std::string	model;		// .mdl or .spr
	int		rendermode = 0;
	int		color[3] = { 0, 0, 0 };
	visual_range_t	alpha = 0.0f;
	int		renderfx = 0;
	visual_range_t	scale = 1.0f;
	visual_range_t	framerate = 0.0f;
	int		width = 0, noise = 0, scrollrate = 0;	// of beams
	visual_range_t	life = 0.0f;
	visual_range_t	radius = 0.0f;	// of lights
	int		beamflags = 0;
	float		decay = 0.0f;
	int		wave = VISUAL_WAVE_CYLINDER;

	bool Has( int field ) const { return ( defined & field ) != 0; }
	void CompleteFrom( const visual_t &other );	// takes the values that are missing here
};

// The look the code uses when the file says nothing else:
// static const visual_default_t TRAIL = visual_default_t( "Spore.Trail" ).Model( "sprites/tinyspit.spr" ).Alpha( 255 );
struct visual_default_t
{
	explicit visual_default_t( const char *visualName ) : name( visualName ) {}

	visual_default_t &Model( const char *path ) { visual.model = path; return Set( VISUAL_MODEL ); }
	visual_default_t &RenderMode( int mode ) { visual.rendermode = mode; return Set( VISUAL_RENDERMODE ); }
	visual_default_t &Color( int r, int g, int b ) { visual.color[0] = r; visual.color[1] = g; visual.color[2] = b; return Set( VISUAL_COLOR ); }
	visual_default_t &Alpha( visual_range_t alpha ) { visual.alpha = alpha; return Set( VISUAL_ALPHA ); }
	visual_default_t &RenderFx( int fx ) { visual.renderfx = fx; return Set( VISUAL_RENDERFX ); }
	visual_default_t &Scale( visual_range_t scale ) { visual.scale = scale; return Set( VISUAL_SCALE ); }
	visual_default_t &Framerate( visual_range_t rate ) { visual.framerate = rate; return Set( VISUAL_FRAMERATE ); }
	visual_default_t &Beam( int width, int noise, int scrollrate = 0 )
	{
		visual.width = width; visual.noise = noise; visual.scrollrate = scrollrate;
		return Set( VISUAL_WIDTH | VISUAL_NOISE | VISUAL_SCROLLRATE );
	}
	visual_default_t &BeamFlags( int flags ) { visual.beamflags = flags; return Set( VISUAL_BEAMFLAGS ); }
	visual_default_t &Life( visual_range_t seconds ) { visual.life = seconds; return Set( VISUAL_LIFE ); }
	visual_default_t &Radius( visual_range_t radius ) { visual.radius = radius; return Set( VISUAL_RADIUS ); }
	visual_default_t &Decay( float decay ) { visual.decay = decay; return Set( VISUAL_DECAY ); }
	visual_default_t &Wave( visual_wave_t wave ) { visual.wave = wave; return Set( VISUAL_WAVE ); }

	const char	*name;
	visual_t		visual;

private:
	visual_default_t &Set( int fields ) { visual.defined |= fields; return *this; }
};

class CVisualSet
{
public:
	void Clear() { m_visuals.clear(); }
	// Returns false if the file cannot be used. Single wrong values are reported and left out.
	bool Read( std::string_view text, std::string_view fileName, config::ErrorList &errors );

	// Makes the visual known, values that the file sets are kept. The pointer stays valid until Clear.
	const visual_t *Define( std::string_view name, const visual_t &standard );
	// also those that only the file knows
	const visual_t *Find( std::string_view name ) const;

	using Visitor = std::function<void( const std::string &name, const visual_t &visual, bool fromFile, bool used )>;
	void ForEach( const Visitor &visitor ) const;

	static const char *RenderModeName( int rendermode );
	static const char *RenderFxName( int renderfx );

private:
	struct Entry
	{
		visual_t	visual;
		bool		fromFile = false;
		bool		used = false;
	};

	std::map<std::string, Entry, config::NoCase> m_visuals;
};
