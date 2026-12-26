/*
effect_light_set.cpp - which sprites, models and beams give light, read from a JSON file
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "effect_light_set.h"
#include "config_file.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstring>

static const char *SCHEMA = R"({
	"type": "object",
	"definitions": {
		"lights": {
			"type": "object",
			"additionalProperties": {
				"type": "object",
				"properties": {
					"radius": { "type": "number", "minimum": 1, "maximum": 2000 },
					"brightness": { "type": "number", "minimum": 0, "maximum": 20 },
					"flicker": { "type": "number", "minimum": 0, "maximum": 1 },
					"shadows": { "type": "boolean" },
					"blast": { "type": "boolean" },
					"color": { "type": ["array", "string", "integer"], "items": { "type": "integer", "minimum": 0, "maximum": 255 }, "minItems": 3, "maxItems": 3 }
				},
				"required": ["radius"],
				"additionalProperties": false
			}
		}
	},
	"properties": {
		"entities": { "$ref": "#/definitions/lights" },
		"beams": { "$ref": "#/definitions/lights" }
	},
	"additionalProperties": false
})";

static std::string LowerCase( std::string_view name )
{
	std::string result( name );
	std::transform( result.begin(), result.end(), result.begin(), []( unsigned char c ) { return (char)std::tolower( c ); });
	return result;
}

bool CEffectLightSet::Read( std::string_view text, std::string_view fileName, std::vector<std::string> &errors )
{
	config::ErrorList errorList;
	rapidjson::Document document;
	const bool valid = config::ParseJson( document, text, SCHEMA, fileName, errorList );
	const auto readLights = [&]( const char *key, LightMap &lights )
	{
		if( !document.HasMember( key ))
			return;
		for( const auto &member : document[key].GetObject( ))
		{
			effect_light_t light;
			light.radius = member.value["radius"].GetFloat();
			if( member.value.HasMember( "brightness" ))
				light.brightness = member.value["brightness"].GetFloat();
			if( member.value.HasMember( "flicker" ))
				light.flicker = member.value["flicker"].GetFloat();
			if( member.value.HasMember( "shadows" ))
				light.shadows = member.value["shadows"].GetBool();
			if( member.value.HasMember( "blast" ))
				light.blast = member.value["blast"].GetBool();
			int color[3];
			if( member.value.HasMember( "color" ))
			{
				light.hasColor = config::ParseColor( member.value["color"], color );
				if( !light.hasColor )
					errorList.Add( fileName, 0, std::string( "\"" ) + member.name.GetString() + "\": \"color\" is not a color" );
				else for( int i = 0; i < 3; i++ )
					light.color[i] = color[i] / 255.0f;
			}
			lights[LowerCase( member.name.GetString( ))] = light;
		}
	};
	if( valid )
	{
		readLights( "entities", m_entities );
		readLights( "beams", m_beams );
	}
	for( const std::string &message : errorList.Messages( ))
		errors.push_back( message );
	return valid;
}

const effect_light_t *CEffectLightSet::Find( const LightMap &lights, std::string_view name )
{
	const auto it = lights.find( LowerCase( name ));
	return it != lights.end() ? &it->second : nullptr;
}

bool MeasureSpriteLight( const unsigned char *data, size_t size, sprite_light_t &result )
{
	// ident, version, type, texture format, bounding radius, width, height, frames, beam length, sync type, colors
	constexpr size_t HEADER = 42, PALETTE = 256 * 3;
	constexpr int INDEX_ALPHA = 2, ALPHA_TEST = 3;
	const auto readInt = [&]( size_t offset )
	{
		int32_t value;
		std::memcpy( &value, data + offset, sizeof( value ));	// little endian like all platforms of the engine
		return value;
	};
	if( size < HEADER + PALETTE || std::memcmp( data, "IDSP", 4 ) || readInt( 4 ) != 2 || ( data[40] | data[41] << 8 ) != 256 )
		return false;

	const int format = readInt( 12 ), numFrames = readInt( 28 );
	const unsigned char *palette = data + HEADER;
	size_t offset = HEADER + PALETTE;
	double color[3] = {};
	result.frames.clear();

	for( int i = 0; i < numFrames; i++ )
	{
		if( size - offset < 20 || readInt( offset ) != 0 )
			break;	// groups of frames are not measured
		const int width = readInt( offset + 12 ), height = readInt( offset + 16 );
		offset += 20;
		if( width <= 0 || height <= 0 || width > 4096 || height > 4096 || size - offset < (size_t)width * height )
			break;

		size_t counts[256] = {};
		for( size_t pixel = 0; pixel < (size_t)width * height; pixel++ )
			counts[data[offset + pixel]]++;
		offset += (size_t)width * height;

		double sum = 0.0;
		for( int c = 0; c < 256; c++ )
		{
			if( !counts[c] || ( format == ALPHA_TEST && c == 255 ))
				continue;
			// the palette of alpha sprites has only the last color, the index is the opacity
			const unsigned char *entry = palette + ( format == INDEX_ALPHA ? 255 : c ) * 3;
			const double weight = (double)counts[c] * ( format == INDEX_ALPHA ? c : std::max( { entry[0], entry[1], entry[2] } ));
			sum += weight;
			for( int k = 0; k < 3; k++ )
				color[k] += entry[k] * weight;
		}
		result.frames.push_back( (float)( sum / ( (double)width * height )));
	}
	if( result.frames.empty( ))
		return false;

	const float brightest = *std::max_element( result.frames.begin(), result.frames.end( ));
	const double largest = std::max( { color[0], color[1], color[2] } );
	if( brightest <= 0.0f || largest <= 0.0 )
		return false;
	for( float &frame : result.frames )
		frame /= brightest;
	for( int k = 0; k < 3; k++ )	// the average of a glow is paler than the light that it seems to give
		result.color[k] = (float)std::pow( color[k] / largest, 1.5 );
	return true;
}
