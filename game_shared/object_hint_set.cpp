/*
object_hint_set.cpp - which entities are marked for the player, read from a JSON file
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "object_hint_set.h"
#include <algorithm>
#include <iterator>

static const char *SCHEMA = R"({
	"type": "object",
	"definitions": {
		"names": { "type": "object", "additionalProperties": { "type": "string" } },
		"visuals": {
			"type": "object",
			"properties": {
				"default": { "type": ["string", "null"] },
				"unusable": { "type": ["string", "null"] },
				"locked": { "type": ["string", "null"] }
			},
			"additionalProperties": false
		}
	},
	"properties": {
		"visuals": {
			"type": "object",
			"additionalProperties": {
				"type": "object",
				"properties": {
					"sprite": { "type": "string", "pattern": "^.+\\.spr$", "maxLength": 63 },
					"color": { "type": ["array", "string", "integer"], "items": { "type": "integer", "minimum": 0, "maximum": 255 }, "minItems": 3, "maxItems": 3 },
					"scale": { "type": "number", "minimum": 0, "exclusiveMinimum": true }
				},
				"additionalProperties": false
			}
		},
		"templates": {
			"type": "object",
			"additionalProperties": {
				"type": "object",
				"properties": {
					"distance": { "type": "number", "minimum": 0, "exclusiveMinimum": true },
					"scan": { "$ref": "#/definitions/visuals" },
					"interaction": { "$ref": "#/definitions/visuals" },
					"vertical_offset": { "type": "number" }
				},
				"additionalProperties": false
			}
		},
		"entity_mapping": { "$ref": "#/definitions/names" },
		"pickup_mapping": { "$ref": "#/definitions/names" },
		"category_mapping": {
			"type": "object",
			"properties": { "ammo": { "type": "string" }, "weapon": { "type": "string" } },
			"additionalProperties": false
		}
	},
	"additionalProperties": false
})";

bool hint_visual_t::operator==( const hint_visual_t &other ) const
{
	return sprite == other.sprite && scale == other.scale && std::equal( std::begin( color ), std::end( color ), std::begin( other.color ));
}

bool CObjectHintSet::Read( std::string_view text, std::string_view fileName, config::ErrorList &errors )
{
	rapidjson::Document document;
	if( !config::ParseJson( document, text, SCHEMA, fileName, errors ))
		return false;

	std::map<std::string, hint_visual_t, config::NoCase> visuals;
	if( document.HasMember( "visuals" ))
	{
		for( const auto &member : document["visuals"].GetObject( ))
		{
			hint_visual_t &visual = visuals[member.name.GetString( )];
			if( member.value.HasMember( "sprite" ))
				visual.sprite = member.value["sprite"].GetString();
			if( member.value.HasMember( "color" ) && !config::ParseColor( member.value["color"], visual.color ))
				errors.Add( fileName, 0, std::string( "visual \"" ) + member.name.GetString() + "\": \"color\" is not a color" );
			if( member.value.HasMember( "scale" ))
				visual.scale = member.value["scale"].GetFloat();
		}
	}

	if( document.HasMember( "templates" ))
	{
		for( const auto &member : document["templates"].GetObject( ))
		{
			const auto readVisuals = [&]( const char *key, hint_visuals_t &result )
			{
				if( !member.value.HasMember( key ))
					return;
				const rapidjson::Value &object = member.value[key];
				const auto readVisual = [&]( const char *name, const hint_visual_t &standard ) -> hint_visual_t
				{
					if( !object.HasMember( name ))
						return standard;
					if( object[name].IsNull( ))
						return hint_visual_t();
					const auto it = visuals.find( object[name].GetString( ));
					if( it != visuals.end( ))
						return it->second;
					errors.Add( fileName, 0, std::string( "template \"" ) + member.name.GetString() + "\": visual \"" + object[name].GetString() + "\" is not defined" );
					return hint_visual_t();
				};
				result.normal = readVisual( "default", hint_visual_t( ));
				result.unusable = readVisual( "unusable", result.normal );
				result.locked = readVisual( "locked", result.normal );
			};

			object_hint_t &hint = m_hints[member.name.GetString( )];
			readVisuals( "scan", hint.scan );
			readVisuals( "interaction", hint.interaction );
			if( member.value.HasMember( "distance" ))
				hint.distance = member.value["distance"].GetFloat();
			if( member.value.HasMember( "vertical_offset" ))
				hint.verticalOffset = member.value["vertical_offset"].GetFloat();
			if( hint.scan.Any( ))
				m_maxDistance = std::max( m_maxDistance, hint.distance );
		}
	}

	const auto readNames = [&]( const char *key, NameMap &names )
	{
		if( !document.HasMember( key ))
			return;
		for( const auto &member : document[key].GetObject( ))
		{
			if( Find( member.value.GetString( )))
				names[member.name.GetString( )] = member.value.GetString();
			else
				errors.Add( fileName, 0, std::string( key ) + ": template \"" + member.value.GetString() + "\" is not defined" );
		}
	};
	readNames( "entity_mapping", m_classes );
	readNames( "pickup_mapping", m_items );
	readNames( "category_mapping", m_categories );
	return true;
}

const object_hint_t *CObjectHintSet::Find( std::string_view name ) const
{
	const auto it = m_hints.find( name );
	return it != m_hints.end() ? &it->second : nullptr;
}

const object_hint_t *CObjectHintSet::FindIn( const NameMap &names, std::string_view name ) const
{
	const auto it = names.find( name );
	return it != names.end() ? Find( it->second ) : nullptr;
}
