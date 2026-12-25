/*
sound_scripts.cpp - named sounds with channel, volume, range and pitch, changeable by a JSON file
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "sound_scripts.h"
#include <algorithm>
#include <cmath>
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
			}
		},
		"additionalProperties": {
			"type": "object",
			"properties": {
				"waves": { "type": "array", "maxItems": 10, "items": { "type": "string", "minLength": 1, "maxLength": 63 } },
				"channel": { "enum": ["auto", "weapon", "voice", "item", "body", "static"] },
				"volume": { "$ref": "#/definitions/range" },
				"attenuation": { "type": ["number", "string"], "minimum": 0, "maximum": 4 },
				"pitch": { "$ref": "#/definitions/range" }
			},
			"additionalProperties": false
		}
	})";

	struct named_value_t
	{
		const char	*name;
		float		value;
	};

	// CHAN_* and ATTN_* of common/const.h
	const named_value_t CHANNELS[] = { { "auto", 0 }, { "weapon", 1 }, { "voice", 2 }, { "item", 3 }, { "body", 4 }, { "static", 6 } };
	const named_value_t ATTENUATIONS[] = { { "none", 0.0f }, { "norm", 0.8f }, { "static", 1.25f }, { "idle", 2.0f } };

	template<size_t N>
	bool FindValue( const named_value_t ( &list )[N], std::string_view name, float &value )
	{
		for( const named_value_t &entry : list )
		{
			if( name == entry.name )
			{
				value = entry.value;
				return true;
			}
		}
		return false;
	}

	bool ParseNumber( const std::string &text, float &value )
	{
		char *end = nullptr;
		value = std::strtof( text.c_str(), &end );
		return !text.empty() && end == text.c_str() + text.size() && std::isfinite( value );
	}

	// 90, "90,110", [90, 110] or { "min": 90, "max": 110 }
	bool ParseRange( const rapidjson::Value &value, float minimum, float maximum, sound_range_t &range )
	{
		sound_range_t result = 0.0f;
		if( value.IsNumber( ))
			result = value.GetFloat();
		else if( value.IsArray( ))
			result = sound_range_t( value[0].GetFloat(), value[1].GetFloat( ));
		else if( value.IsObject( ))
			result = sound_range_t( value["min"].GetFloat(), value["max"].GetFloat( ));
		else
		{
			const std::string text( value.GetString(), value.GetStringLength( ));
			const size_t comma = text.find( ',' );
			if( !ParseNumber( text.substr( 0, comma ), result.min ))
				return false;
			result.max = result.min;
			if( comma != std::string::npos && !ParseNumber( text.substr( comma + 1 ), result.max ))
				return false;
		}

		if( !( result.min >= minimum && result.max <= maximum && result.min <= result.max ))
			return false;
		range = result;
		return true;
	}

	char ToLower( char c )
	{
		return ( c >= 'A' && c <= 'Z' ) ? char( c + 'a' - 'A' ) : c;
	}
}

bool CSoundScripts::NoCase::operator()( std::string_view a, std::string_view b ) const
{
	return std::lexicographical_compare( a.begin(), a.end(), b.begin(), b.end(), []( char x, char y ) { return ToLower( x ) < ToLower( y ); } );
}

void CSoundScripts::Clear()
{
	m_scripts.clear();
}

bool CSoundScripts::Read( std::string_view text, std::string_view fileName, config::ErrorList &errors )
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

		auto Report = [&]( const char *key, const char *message )
		{
			errors.Add( fileName, 0, "\"" + name + "\": \"" + key + "\" " + message );
		};

		if( value.HasMember( "waves" ))
		{
			for( const auto &wave : value["waves"].GetArray( ))
				entry.script.waves.emplace_back( wave.GetString(), wave.GetStringLength( ));
			entry.hasWaves = true;	// an empty list silences the sound
		}
		if( value.HasMember( "channel" ))
		{
			float channel = 0.0f;
			entry.hasChannel = FindValue( CHANNELS, value["channel"].GetString(), channel );
			entry.script.channel = (int)channel;
		}
		if( value.HasMember( "volume" ))
		{
			entry.hasVolume = ParseRange( value["volume"], 0.0f, 1.0f, entry.script.volume );
			if( !entry.hasVolume )
				Report( "volume", "must be a number or a range from 0 to 1" );
		}
		if( value.HasMember( "pitch" ))
		{
			entry.hasPitch = ParseRange( value["pitch"], 1.0f, 255.0f, entry.script.pitch );
			if( !entry.hasPitch )
				Report( "pitch", "must be a number or a range from 1 to 255" );
		}
		if( value.HasMember( "attenuation" ))
		{
			const rapidjson::Value &attenuation = value["attenuation"];
			if( attenuation.IsNumber( ))
			{
				entry.script.attenuation = attenuation.GetFloat();
				entry.hasAttenuation = true;
			}
			else
			{
				entry.hasAttenuation = FindValue( ATTENUATIONS, attenuation.GetString(), entry.script.attenuation );
				if( !entry.hasAttenuation )
					Report( "attenuation", "must be a number from 0 to 4, \"norm\", \"idle\", \"static\" or \"none\"" );
			}
		}
		m_scripts.emplace( name, std::move( entry ));	// a name that exists twice was reported by ParseJson
	}
	return true;
}

const sound_script_t *CSoundScripts::Complete( const char *name, const sound_script_t &standard )
{
	auto it = m_scripts.find( std::string_view( name ));
	if( it == m_scripts.end( ))
		it = m_scripts.emplace( name, Entry( )).first;

	Entry &entry = it->second;
	if( !entry.defined )
	{
		if( !entry.hasWaves ) entry.script.waves = standard.waves;
		if( !entry.hasChannel ) entry.script.channel = standard.channel;
		if( !entry.hasVolume ) entry.script.volume = standard.volume;
		if( !entry.hasAttenuation ) entry.script.attenuation = standard.attenuation;
		if( !entry.hasPitch ) entry.script.pitch = standard.pitch;
		entry.defined = true;
	}
	return &entry.script;
}

const sound_script_t *CSoundScripts::Define( const sound_script_default_t &standard )
{
	// called for every entity that is created
	if( const sound_script_t *script = Find( standard.name ))
		return script;

	sound_script_t script;
	script.waves.assign( standard.waves.begin(), standard.waves.end( ));
	script.channel = standard.channel;
	script.volume = standard.volume;
	script.attenuation = standard.attenuation;
	script.pitch = standard.pitch;
	return Complete( standard.name, script );
}

const sound_script_t *CSoundScripts::Define( const char *name, const sound_script_default_t &base )
{
	if( const sound_script_t *script = Find( name ))
		return script;
	return Complete( name, *Define( base ));
}

const sound_script_t *CSoundScripts::Find( std::string_view name ) const
{
	const auto it = m_scripts.find( name );
	return it != m_scripts.end() && it->second.defined ? &it->second.script : nullptr;
}

void CSoundScripts::ForEach( const Visitor &visitor ) const
{
	for( const auto &[name, entry] : m_scripts )
		visitor( name, entry.script, entry.fromFile, entry.defined );
}

const char *CSoundScripts::ChannelName( int channel )
{
	for( const named_value_t &entry : CHANNELS )
	{
		if( (int)entry.value == channel )
			return entry.name;
	}
	return "unknown";
}
