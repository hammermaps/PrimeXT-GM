/*
warpball_set.cpp - looks and sounds of teleport effects by name, from a JSON file
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "warpball_set.h"
#include <algorithm>
#include <functional>
#include <vector>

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
			"visual": { "type": ["object", "null"] },
			"sound": {
				"type": ["object", "null"],
				"properties": {
					"sound": { "type": "string", "minLength": 1, "maxLength": 63 },
					"volume": { "$ref": "#/definitions/range" },
					"pitch": { "$ref": "#/definitions/range" },
					"attenuation": { "type": ["number", "string"], "minimum": 0, "maximum": 4 }
				},
				"additionalProperties": false
			}
		},
		"properties": {
			"entity_mappings": {
				"type": "object",
				"additionalProperties": { "type": "object", "additionalProperties": { "type": "string", "minLength": 1 } }
			},
			"templates": {
				"type": "object",
				"additionalProperties": {
					"type": "object",
					"properties": {
						"inherits": { "type": "string" },
						"sound1": { "$ref": "#/definitions/sound" },
						"sound2": { "$ref": "#/definitions/sound" },
						"sprite1": { "$ref": "#/definitions/visual" },
						"sprite2": { "$ref": "#/definitions/visual" },
						"beam": { "$ref": "#/definitions/visual" },
						"beam_radius": { "type": "integer", "minimum": 1, "maximum": 4096 },
						"beam_count": { "$ref": "#/definitions/range" },
						"light": { "$ref": "#/definitions/visual" },
						"shake": {
							"type": ["object", "null"],
							"properties": {
								"radius": { "type": "number", "minimum": 0 },
								"duration": { "type": "number", "minimum": 0 },
								"frequency": { "type": "number", "minimum": 0, "maximum": 255 },
								"amplitude": { "type": "number", "minimum": 0, "maximum": 16 }
							},
							"additionalProperties": false
						},
						"ai_sound": {
							"type": ["object", "null"],
							"properties": {
								"type": { "enum": ["none", "combat", "world", "player", "carcass", "meat", "danger", "garbage"] },
								"duration": { "type": "number", "minimum": 0 },
								"radius": { "type": "integer", "minimum": 0 }
							},
							"additionalProperties": false
						},
						"spawn_delay": { "type": "number", "minimum": 0, "maximum": 60 },
						"position": {
							"type": ["object", "null"],
							"properties": { "vertical_shift": { "type": "number" } },
							"additionalProperties": false
						}
					},
					"additionalProperties": false
				}
			}
		},
		"required": ["templates"],
		"additionalProperties": false
	})";

	// bits_SOUND_* of server/soundent.h
	int AiSoundType( std::string_view name )
	{
		const char *NAMES[] = { "combat", "world", "player", "carcass", "meat", "danger", "garbage" };
		for( size_t i = 0; i < std::size( NAMES ); i++ )
		{
			if( name == NAMES[i] )
				return 1 << i;
		}
		return 0;
	}

	void ReadSound( const rapidjson::Value &value, warpball_sound_t &sound, const std::function<void( const char * )> &report )
	{
		if( value.IsNull( ))
		{
			sound.sample.clear();
			return;
		}
		if( value.HasMember( "sound" ))
			sound.sample = value["sound"].GetString();
		if( value.HasMember( "volume" ) && !config::ParseRange( value["volume"], 0.0f, 1.0f, sound.volume.min, sound.volume.max ))
			report( "volume must be from 0 to 1" );
		if( value.HasMember( "pitch" ) && !config::ParseRange( value["pitch"], 1.0f, 255.0f, sound.pitch.min, sound.pitch.max ))
			report( "pitch must be from 1 to 255" );
		if( value.HasMember( "attenuation" ) && !ReadAttenuation( value["attenuation"], sound.attenuation ))
			report( "attenuation must be a number from 0 to 4, \"norm\", \"idle\", \"static\" or \"none\"" );
	}

	// the keys are those of visuals.json
	void ReadVisual( const rapidjson::Value &value, visual_t &visual, const std::string &name, std::string_view fileName, config::ErrorList &errors )
	{
		if( value.IsNull( ))
		{
			visual = visual_t();
			return;
		}
		CVisualSet part;
		if( !part.Read( config::WrapJson( name, value ), fileName, errors ))
			return;
		visual_t changed = *part.Find( name );
		changed.CompleteFrom( visual );
		visual = changed;
	}
}

warpball_t::warpball_t()
{
	const visual_default_t base = visual_default_t( "" ).Color( 77, 210, 130 ).Alpha( 255 ).Framerate( 12 ).Scale( 1.0f )
		.RenderMode( 3 ).RenderFx( 14 );	// glow that doesn't become smaller with the distance
	sprites[0] = visual_default_t( base ).Model( "sprites/Fexplo1.spr" ).visual;
	sprites[1] = visual_default_t( base ).Model( "sprites/xflare1.spr" ).visual;
	beam = visual_default_t( "" ).Model( "sprites/lgtning.spr" ).Color( 20, 243, 20 ).Alpha( 220 ).Beam( 30, 65, 35 ).Life( { 0.5f, 1.6f } ).visual;
	light = visual_default_t( "" ).Life( 1.5f ).visual;
	sounds[0].sample = "debris/beamstart2.wav";
	sounds[1].sample = "debris/beamstart7.wav";
}

void CWarpballSet::Clear()
{
	m_templates.clear();
	m_mappings.clear();
}

bool CWarpballSet::Read( std::string_view text, std::string_view fileName, config::ErrorList &errors )
{
	rapidjson::Document document;
	if( !config::ParseJson( document, text, SCHEMA, fileName, errors ))
		return false;

	const rapidjson::Value &templates = document["templates"];
	std::vector<std::string> chain;	// templates that are being read, to find loops

	std::function<const warpball_t *( const std::string & )> Load = [&]( const std::string &name ) -> const warpball_t *
	{
		if( const auto it = m_templates.find( name ); it != m_templates.end( ))
			return &it->second;

		const rapidjson::Value &value = templates[name.c_str()];
		auto Report = [&]( const std::string &message ) { errors.Add( fileName, 0, "template \"" + name + "\": " + message ); };
		warpball_t result;

		if( value.HasMember( "inherits" ))
		{
			const std::string parent = value["inherits"].GetString();
			chain.push_back( name );
			if( std::find( chain.begin(), chain.end(), parent ) != chain.end( ))
				Report( "it inherits from itself through \"" + parent + "\"" );
			else if( !templates.HasMember( parent.c_str( )))
				Report( "there is no template \"" + parent + "\" to inherit from" );
			else
				result = *Load( parent );
			chain.pop_back();
		}

		for( int i = 0; i < 2; i++ )
		{
			const std::string number = std::to_string( i + 1 );
			if( const auto it = value.FindMember( ( "sound" + number ).c_str( )); it != value.MemberEnd( ))
				ReadSound( it->value, result.sounds[i], [&]( const char *message ) { Report( "sound" + number + ": " + message ); } );
			if( const auto it = value.FindMember( ( "sprite" + number ).c_str( )); it != value.MemberEnd( ))
				ReadVisual( it->value, result.sprites[i], name + ".sprite" + number, fileName, errors );
		}
		if( value.HasMember( "beam" )) ReadVisual( value["beam"], result.beam, name + ".beam", fileName, errors );
		if( value.HasMember( "light" ))
		{
			ReadVisual( value["light"], result.light, name + ".light", fileName, errors );
			if( !value["light"].IsNull( ))
				result.light.CompleteFrom( visual_default_t( "" ).Radius( 192.0f ).Life( 1.5f ).visual );
		}
		if( value.HasMember( "beam_radius" )) result.beamRadius = value["beam_radius"].GetInt();
		if( value.HasMember( "beam_count" ) && !config::ParseRange( value["beam_count"], 0.0f, 100.0f, result.beamCount.min, result.beamCount.max ))
			Report( "beam_count must be from 0 to 100" );
		if( value.HasMember( "spawn_delay" )) result.spawnDelay = value["spawn_delay"].GetFloat();
		if( value.HasMember( "shake" ))
		{
			const rapidjson::Value &shake = value["shake"];
			if( shake.IsNull( ))
				result.shake = {};
			else
			{
				if( shake.HasMember( "radius" )) result.shake.radius = shake["radius"].GetFloat();
				if( shake.HasMember( "duration" )) result.shake.duration = shake["duration"].GetFloat();
				if( shake.HasMember( "frequency" )) result.shake.frequency = shake["frequency"].GetFloat();
				if( shake.HasMember( "amplitude" )) result.shake.amplitude = shake["amplitude"].GetFloat();
			}
		}
		if( value.HasMember( "ai_sound" ))
		{
			const rapidjson::Value &sound = value["ai_sound"];
			if( sound.IsNull( ))
				result.aiSound = {};
			else
			{
				if( sound.HasMember( "type" )) result.aiSound.type = AiSoundType( sound["type"].GetString( ));
				if( sound.HasMember( "radius" )) result.aiSound.radius = sound["radius"].GetInt();
				if( sound.HasMember( "duration" )) result.aiSound.duration = sound["duration"].GetFloat();
			}
		}
		if( value.HasMember( "position" ))
		{
			const rapidjson::Value &position = value["position"];
			result.hasShift = !position.IsNull() && ( result.hasShift || position.HasMember( "vertical_shift" ));
			if( !position.IsNull() && position.HasMember( "vertical_shift" ))
				result.verticalShift = position["vertical_shift"].GetFloat();
		}
		return &m_templates.emplace( name, std::move( result )).first->second;
	};

	for( const auto &member : templates.GetObject( ))
		Load( member.name.GetString( ));

	if( !document.HasMember( "entity_mappings" ))
		return true;
	for( const auto &member : document["entity_mappings"].GetObject( ))
	{
		const std::string name = member.name.GetString();
		Mapping &mapping = m_mappings[name];
		for( const auto &pair : member.value.GetObject( ))
		{
			const std::string target = pair.value.GetString();
			if( m_templates.count( target ))
				mapping[pair.name.GetString()] = target;
			else
				errors.Add( fileName, 0, "entity_mappings \"" + name + "\": there is no template \"" + target + "\"" );
		}
		if( !mapping.count( "default" ))
			errors.Add( fileName, 0, "entity_mappings \"" + name + "\" has no valid \"default\"" );
	}
	return true;
}

const warpball_t *CWarpballSet::Find( std::string_view name, std::string_view className ) const
{
	if( const auto it = m_templates.find( std::string( name )); it != m_templates.end( ))
		return &it->second;

	const auto mapping = m_mappings.find( std::string( name ));
	if( mapping == m_mappings.end( ))
		return nullptr;
	auto entry = mapping->second.find( std::string( className ));
	if( entry == mapping->second.end( ))
		entry = mapping->second.find( "default" );
	return entry != mapping->second.end() ? &m_templates.at( entry->second ) : nullptr;
}
