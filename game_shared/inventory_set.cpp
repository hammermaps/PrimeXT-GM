/*
inventory_set.cpp - limits and looks of the items in the inventory of the player, from templates/inventory.json
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "inventory_set.h"
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

static const char *SCHEMA = R"({
	"type": "object",
	"definitions": {
		"special_item": {
			"type": "object",
			"properties": { "max_count": { "type": "integer", "minimum": 0, "maximum": 32767 } },
			"additionalProperties": false
		}
	},
	"properties": {
		"items": {
			"type": "object",
			"additionalProperties": {
				"type": "object",
				"properties": {
					"max_count": { "type": "integer", "minimum": 0, "maximum": 32767 },
					"pickup_template": { "type": ["string", "object"] }
				},
				"additionalProperties": false
			}
		},
		"special_items": {
			"type": "object",
			"properties": {
				"item_antidote": { "$ref": "#/definitions/special_item" },
				"item_radiation": { "$ref": "#/definitions/special_item" },
				"item_adrenaline": { "$ref": "#/definitions/special_item" }
			},
			"additionalProperties": false
		}
	},
	"additionalProperties": false
})";

void CInventorySet::Clear()
{
	m_items.clear();
	m_specialLimits.clear();
	m_ownTemplates.clear();
}

bool CInventorySet::Read( std::string_view text, std::string_view fileName, config::ErrorList &errors )
{
	rapidjson::Document document;
	if( !config::ParseJson( document, text, SCHEMA, fileName, errors ))
		return false;

	rapidjson::Document templates;
	templates.SetObject();
	if( document.HasMember( "items" ))
	{
		for( auto &member : document["items"].GetObject( ))
		{
			const std::string name = member.name.GetString();
			inventory_item_t item;
			if( member.value.HasMember( "max_count" ))
				item.maxCount = member.value["max_count"].GetInt();
			if( member.value.HasMember( "pickup_template" ))
			{
				const rapidjson::Value &pickup = member.value["pickup_template"];
				if( pickup.IsString( ))
					item.pickupTemplate = pickup.GetString();
				else
				{
					item.pickupTemplate = name + "##pickup_template";
					if( !templates.HasMember( item.pickupTemplate.c_str( )))
					{
						rapidjson::Value key( item.pickupTemplate.c_str(), templates.GetAllocator( ));
						templates.AddMember( key, rapidjson::Value( pickup, templates.GetAllocator( )), templates.GetAllocator( ));
					}
				}
			}
			m_items.emplace( name, std::move( item ));	// a name that exists twice was reported by ParseJson
		}
	}
	if( document.HasMember( "special_items" ))
	{
		for( const auto &member : document["special_items"].GetObject( ))
		{
			if( member.value.HasMember( "max_count" ))
				m_specialLimits[member.name.GetString( )] = member.value["max_count"].GetInt();
		}
	}

	if( !templates.ObjectEmpty( ))
	{
		rapidjson::StringBuffer buffer;
		rapidjson::Writer<rapidjson::StringBuffer> writer( buffer );
		templates.Accept( writer );
		m_ownTemplates.assign( buffer.GetString(), buffer.GetSize( ));
	}
	return true;
}

const inventory_item_t *CInventorySet::Find( std::string_view name ) const
{
	const auto it = m_items.find( name );
	return it != m_items.end() ? &it->second : nullptr;
}

int CInventorySet::SpecialLimit( std::string_view className ) const
{
	const auto it = m_specialLimits.find( className );
	return it != m_specialLimits.end() ? it->second : 0;
}
