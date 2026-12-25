/*
visual_set.cpp - named looks of sprites, models, beams and lights, changeable by a JSON file
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "visual_set.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace
{
	const char *SCHEMA = R"({
		"type": "object",
		"definitions": {
			"range": {
				"type": ["number", "string", "array", "object"],
				"items": { "type": "number" }, "minItems": 2, "maxItems": 2,
				"properties": { "min": { "type": "number" }, "max": { "type": "number" } },
				"required": ["min", "max"],
				"additionalProperties": false
			},
			"byte": { "type": "integer", "minimum": 0, "maximum": 255 },
			"path": { "type": "string", "minLength": 1, "maxLength": 63 }
		},
		"additionalProperties": {
			"type": "object",
			"properties": {
				"model": { "$ref": "#/definitions/path" },
				"sprite": { "$ref": "#/definitions/path" },
				"rendermode": { "type": ["string", "integer"], "minimum": 0, "maximum": 5 },
				"color": { "type": ["string", "array", "integer"], "items": { "$ref": "#/definitions/byte" }, "minItems": 3, "maxItems": 3 },
				"alpha": { "$ref": "#/definitions/range" },
				"renderfx": { "type": ["string", "integer"], "minimum": 0, "maximum": 255 },
				"scale": { "$ref": "#/definitions/range" },
				"framerate": { "$ref": "#/definitions/range" },
				"width": { "type": "integer", "minimum": 1, "maximum": 255 },
				"noise": { "$ref": "#/definitions/byte" },
				"scrollrate": { "$ref": "#/definitions/byte" },
				"life": { "$ref": "#/definitions/range" },
				"radius": { "$ref": "#/definitions/range" },
				"beamflags": { "type": "array", "items": { "type": "string" } },
				"decay": { "type": "number", "minimum": 0 },
				"wave": { "enum": ["cylinder", "torus", "disk"] }
			},
			"additionalProperties": false
		}
	})";

	struct named_value_t
	{
		const char	*name;
		int		value;
	};

	// kRender*, kRenderFx* and BEAM_* of common/const.h
	const named_value_t RENDERMODES[] = { { "normal", 0 }, { "color", 1 }, { "texture", 2 }, { "glow", 3 }, { "solid", 4 }, { "additive", 5 } };
	const named_value_t RENDERFX[] = { { "normal", 0 }, { "constant glow", 14 }, { "distort", 15 }, { "hologram", 16 }, { "glow shell", 19 } };
	const named_value_t BEAMFLAGS[] = { { "sine", 0x10 }, { "solid", 0x20 }, { "shadein", 0x40 }, { "shadeout", 0x80 } };
	const named_value_t WAVES[] = { { "cylinder", VISUAL_WAVE_CYLINDER }, { "torus", VISUAL_WAVE_TORUS }, { "disk", VISUAL_WAVE_DISK } };

	template<size_t N>
	bool FindValue( const named_value_t ( &list )[N], std::string_view name, int &value )
	{
		const config::NoCase less;
		for( const named_value_t &entry : list )
		{
			if( !less( name, entry.name ) && !less( entry.name, name ))
			{
				value = entry.value;
				return true;
			}
		}
		return false;
	}

	template<size_t N>
	const char *NameOf( const named_value_t ( &list )[N], int value )
	{
		for( const named_value_t &entry : list )
		{
			if( entry.value == value )
				return entry.name;
		}
		return "unknown";
	}

	template<size_t N>
	bool ReadNameOrNumber( const rapidjson::Value &value, const named_value_t ( &list )[N], int &result )
	{
		if( value.IsInt( ))
		{
			result = value.GetInt();
			return true;
		}
		return FindValue( list, value.GetString(), result );
	}

	// [255, 128, 0], "255 128 0", "#FF8000" or 0xFF8000 as a number
	bool ReadColor( const rapidjson::Value &value, int ( &color )[3] )
	{
		int result[3];
		if( value.IsArray( ))
		{
			for( int i = 0; i < 3; i++ )
				result[i] = value[i].GetInt();
		}
		else if( value.IsInt( ))
		{
			if( value.GetInt() < 0 || value.GetInt() > 0xFFFFFF )
				return false;
			for( int i = 0; i < 3; i++ )
				result[i] = ( value.GetInt() >> ( 16 - i * 8 )) & 0xFF;
		}
		else
		{
			const std::string text( value.GetString(), value.GetStringLength( ));
			int end = 0;
			if( text.size() == 7 && std::sscanf( text.c_str(), "#%2x%2x%2x%n", (unsigned *)&result[0], (unsigned *)&result[1], (unsigned *)&result[2], &end ) == 3 && end == 7 )
				;
			else if( std::sscanf( text.c_str(), "%d %d %d%n", &result[0], &result[1], &result[2], &end ) != 3 || end != (int)text.size( ))
				return false;
		}
		for( int i = 0; i < 3; i++ )
		{
			if( result[i] < 0 || result[i] > 255 )
				return false;
		}
		std::copy( result, result + 3, color );
		return true;
	}
}

void visual_t::CompleteFrom( const visual_t &other )
{
	const int missing = other.defined & ~defined;
	if( missing & VISUAL_MODEL ) model = other.model;
	if( missing & VISUAL_RENDERMODE ) rendermode = other.rendermode;
	if( missing & VISUAL_COLOR ) std::copy( other.color, other.color + 3, color );
	if( missing & VISUAL_ALPHA ) alpha = other.alpha;
	if( missing & VISUAL_RENDERFX ) renderfx = other.renderfx;
	if( missing & VISUAL_SCALE ) scale = other.scale;
	if( missing & VISUAL_FRAMERATE ) framerate = other.framerate;
	if( missing & VISUAL_WIDTH ) width = other.width;
	if( missing & VISUAL_NOISE ) noise = other.noise;
	if( missing & VISUAL_SCROLLRATE ) scrollrate = other.scrollrate;
	if( missing & VISUAL_LIFE ) life = other.life;
	if( missing & VISUAL_RADIUS ) radius = other.radius;
	if( missing & VISUAL_BEAMFLAGS ) beamflags = other.beamflags;
	if( missing & VISUAL_DECAY ) decay = other.decay;
	if( missing & VISUAL_WAVE ) wave = other.wave;
	defined |= other.defined;
}

bool CVisualSet::Read( std::string_view text, std::string_view fileName, config::ErrorList &errors )
{
	rapidjson::Document document;
	if( !config::ParseJson( document, text, SCHEMA, fileName, errors ))
		return false;

	for( const auto &member : document.GetObject( ))
	{
		const std::string name( member.name.GetString(), member.name.GetStringLength( ));
		const rapidjson::Value &value = member.value;
		Entry entry;
		entry.fromFile = true;
		visual_t &visual = entry.visual;

		auto Report = [&]( const char *key, const char *message )
		{
			errors.Add( fileName, 0, "\"" + name + "\": \"" + key + "\" " + message );
		};
		auto ReadRange = [&]( const char *key, int field, float minimum, float maximum, visual_range_t &range )
		{
			if( !value.HasMember( key ))
				return;
			if( config::ParseRange( value[key], minimum, maximum, range.min, range.max ))
				visual.defined |= field;
			else
				Report( key, "is no number or range in the allowed limits" );
		};
		auto ReadInt = [&]( const char *key, int field, int &number )
		{
			if( !value.HasMember( key ))
				return;
			number = value[key].GetInt();
			visual.defined |= field;
		};

		for( const char *key : { "sprite", "model" } )
		{
			if( !value.HasMember( key ))
				continue;
			visual.model = value[key].GetString();
			visual.defined |= VISUAL_MODEL;
		}
		if( value.HasMember( "rendermode" ))
		{
			if( ReadNameOrNumber( value["rendermode"], RENDERMODES, visual.rendermode ))
				visual.defined |= VISUAL_RENDERMODE;
			else
				Report( "rendermode", "must be \"normal\", \"color\", \"texture\", \"glow\", \"solid\" or \"additive\"" );
		}
		if( value.HasMember( "renderfx" ))
		{
			if( ReadNameOrNumber( value["renderfx"], RENDERFX, visual.renderfx ))
				visual.defined |= VISUAL_RENDERFX;
			else
				Report( "renderfx", "must be \"normal\", \"constant glow\", \"distort\", \"hologram\" or \"glow shell\"" );
		}
		if( value.HasMember( "color" ))
		{
			if( ReadColor( value["color"], visual.color ))
				visual.defined |= VISUAL_COLOR;
			else
				Report( "color", "must be [red, green, blue], \"red green blue\" or \"#RRGGBB\"" );
		}
		ReadRange( "alpha", VISUAL_ALPHA, 0.0f, 255.0f, visual.alpha );
		ReadRange( "scale", VISUAL_SCALE, 0.0f, 100.0f, visual.scale );
		ReadRange( "framerate", VISUAL_FRAMERATE, 0.0f, 255.0f, visual.framerate );
		ReadRange( "life", VISUAL_LIFE, 0.0f, 25.5f, visual.life );
		ReadRange( "radius", VISUAL_RADIUS, 0.0f, 2550.0f, visual.radius );
		ReadInt( "width", VISUAL_WIDTH, visual.width );
		ReadInt( "noise", VISUAL_NOISE, visual.noise );
		ReadInt( "scrollrate", VISUAL_SCROLLRATE, visual.scrollrate );
		if( value.HasMember( "beamflags" ))
		{
			visual.defined |= VISUAL_BEAMFLAGS;
			for( const auto &item : value["beamflags"].GetArray( ))
			{
				int flag = 0;
				if( !FindValue( BEAMFLAGS, item.GetString(), flag ))
					Report( "beamflags", "may contain \"sine\", \"solid\", \"shadein\" and \"shadeout\"" );
				visual.beamflags |= flag;
			}
		}
		if( value.HasMember( "decay" ))
		{
			visual.decay = value["decay"].GetFloat();
			visual.defined |= VISUAL_DECAY;
		}
		if( value.HasMember( "wave" ) && FindValue( WAVES, value["wave"].GetString(), visual.wave ))
			visual.defined |= VISUAL_WAVE;

		m_visuals.emplace( name, std::move( entry ));	// a name that exists twice was reported by ParseJson
	}
	return true;
}

const visual_t *CVisualSet::Define( std::string_view name, const visual_t &standard )
{
	auto it = m_visuals.find( name );
	if( it == m_visuals.end( ))
		it = m_visuals.emplace( std::string( name ), Entry( )).first;

	Entry &entry = it->second;
	if( !entry.used )
	{
		entry.visual.CompleteFrom( standard );
		entry.used = true;
	}
	return &entry.visual;
}

const visual_t *CVisualSet::Find( std::string_view name ) const
{
	const auto it = m_visuals.find( name );
	return it != m_visuals.end() ? &it->second.visual : nullptr;
}

void CVisualSet::ForEach( const Visitor &visitor ) const
{
	for( const auto &[name, entry] : m_visuals )
		visitor( name, entry.visual, entry.fromFile, entry.used );
}

const char *CVisualSet::RenderModeName( int rendermode )
{
	return NameOf( RENDERMODES, rendermode );
}

const char *CVisualSet::RenderFxName( int renderfx )
{
	return NameOf( RENDERFX, renderfx );
}
