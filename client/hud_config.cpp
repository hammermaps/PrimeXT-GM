/*
hud_config.cpp - texts and settings of the journal, message boxes and inventory of the HUD
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "hud_config.h"

#define COLOR_DEFINITIONS R"("definitions": {
		"color": { "type": ["array", "string", "integer"], "items": { "type": "integer", "minimum": 0, "maximum": 255 }, "minItems": 3, "maxItems": 3 },
		"alpha": { "type": "integer", "minimum": 0, "maximum": 255 },)"

static const char *MESSAGES_SCHEMA = R"({
	"type": "object",
	"additionalProperties": {
		"type": ["string", "object"],
		"properties": { "file": { "type": "string", "minLength": 1 } },
		"required": ["file"],
		"additionalProperties": false
	}
})";

static const char *JOURNAL_SCHEMA = "{" COLOR_DEFINITIONS R"(
		"part": { "type": "number", "minimum": 0, "maximum": 1 }
	},
	"type": "object",
	"properties": {
		"sections": {
			"type": "object",
			"additionalProperties": {
				"type": "object",
				"properties": {
					"header": { "type": "string" },
					"notification": { "type": "string" },
					"notification_right": { "type": "string" },
					"sound": { "type": ["boolean", "string"] },
					"show_inventory": { "type": "boolean" },
					"always_show": { "type": "boolean" }
				},
				"additionalProperties": false
			}
		},
		"geometry": {
			"type": "object",
			"properties": {
				"width": { "type": "number", "minimum": 0.1, "maximum": 1 },
				"height": { "type": "number", "minimum": 0.1, "maximum": 1 },
				"padding_horizontal": { "type": "number", "minimum": 0, "maximum": 0.4 },
				"padding_vertical": { "type": "number", "minimum": 0, "maximum": 0.4 }
			},
			"additionalProperties": false
		},
		"notification_position": {
			"type": "object",
			"properties": { "x": { "$ref": "#/definitions/part" }, "y": { "$ref": "#/definitions/part" } },
			"additionalProperties": false
		},
		"render": {
			"type": "object",
			"properties": {
				"text_color": { "$ref": "#/definitions/color" },
				"notification_text_color": { "$ref": "#/definitions/color" },
				"background_color": { "$ref": "#/definitions/color" },
				"background_alpha": { "$ref": "#/definitions/alpha" },
				"background_additive": { "type": "boolean" },
				"frame_color": { "$ref": "#/definitions/color" },
				"frame_alpha": { "$ref": "#/definitions/alpha" },
				"frame_additive": { "type": "boolean" }
			},
			"additionalProperties": false
		}
	},
	"additionalProperties": false
})";

static const char *INVENTORY_SCHEMA = "{" COLOR_DEFINITIONS R"(
		"item": {
			"type": "object",
			"properties": {
				"sprite": { "type": ["string", "null"] },
				"color": { "$ref": "#/definitions/color" },
				"alpha": { "$ref": "#/definitions/alpha" },
				"position": { "type": "string", "enum": ["topleft", "status", "topright", "bottom", "hide"] },
				"show_in_history": { "type": "boolean" },
				"show_in_journal": { "type": "boolean" },
				"show_count_when_one": { "type": "boolean" }
			},
			"additionalProperties": false
		}
	},
	"type": "object",
	"properties": {
		"default_sprite_alpha": { "$ref": "#/definitions/alpha" },
		"sprite_alpha": { "$ref": "#/definitions/alpha" },
		"text_alpha": { "$ref": "#/definitions/alpha" },
		"items": { "type": "object", "additionalProperties": { "$ref": "#/definitions/item" } },
		"special_items": {
			"type": "object",
			"properties": {
				"item_antidote": { "$ref": "#/definitions/item" },
				"item_radiation": { "$ref": "#/definitions/item" },
				"item_adrenaline": { "$ref": "#/definitions/item" }
			},
			"additionalProperties": false
		}
	},
	"additionalProperties": false
})";

static void Get( const rapidjson::Value &object, const char *name, std::string &result )
{
	if( object.HasMember( name ) && object[name].IsString( ))
		result.assign( object[name].GetString(), object[name].GetStringLength( ));
}

static void Get( const rapidjson::Value &object, const char *name, bool &result )
{
	if( object.HasMember( name ))
		result = object[name].GetBool();
}

static void Get( const rapidjson::Value &object, const char *name, int &result )
{
	if( object.HasMember( name ))
		result = object[name].GetInt();
}

static void Get( const rapidjson::Value &object, const char *name, float &result )
{
	if( object.HasMember( name ))
		result = object[name].GetFloat();
}

static void Get( const rapidjson::Value &object, const char *name, std::optional<hud_color_t> &result, std::string_view fileName, config::ErrorList &errors )
{
	hud_color_t color;
	if( !object.HasMember( name ))
		return;
	if( config::ParseColor( object[name], color.rgb ))
		result = color;
	else
		errors.Add( fileName, 0, std::string( "\"" ) + name + "\" is not a color" );
}

bool CMessageTexts::Read( std::string_view text, std::string_view fileName, config::ErrorList &errors, const ReadFile &readFile )
{
	rapidjson::Document document;
	if( !config::ParseJson( document, text, MESSAGES_SCHEMA, fileName, errors ))
		return false;

	for( const auto &member : document.GetObject( ))
	{
		std::string message;
		if( member.value.IsString( ))
			message.assign( member.value.GetString(), member.value.GetStringLength( ));
		else if( !readFile( member.value["file"].GetString(), message ))
		{
			errors.Add( fileName, 0, std::string( "file \"" ) + member.value["file"].GetString() + "\" not found" );
			continue;
		}
		m_texts[member.name.GetString( )] = std::move( message );
	}
	return true;
}

const std::string *CMessageTexts::Find( std::string_view name ) const
{
	const auto it = m_texts.find( name );
	return it != m_texts.end() ? &it->second : nullptr;
}

bool journal_config_t::Read( std::string_view text, std::string_view fileName, config::ErrorList &errors )
{
	rapidjson::Document document;
	if( !config::ParseJson( document, text, JOURNAL_SCHEMA, fileName, errors ))
		return false;

	if( document.HasMember( "sections" ))
	{
		for( const auto &member : document["sections"].GetObject( ))
		{
			journal_section_t section;
			section.name = member.name.GetString();
			Get( member.value, "header", section.header );
			Get( member.value, "notification", section.notification );
			Get( member.value, "notification_right", section.notificationRight );
			Get( member.value, "sound", section.sound );
			if( member.value.HasMember( "sound" ) && member.value["sound"].IsTrue( ))
				section.sound = "misc/talk.wav";
			Get( member.value, "show_inventory", section.showInventory );
			Get( member.value, "always_show", section.alwaysShow );
			sections.push_back( std::move( section ));
		}
	}
	if( document.HasMember( "geometry" ))
	{
		const rapidjson::Value &geometry = document["geometry"];
		Get( geometry, "width", width );
		Get( geometry, "height", height );
		Get( geometry, "padding_horizontal", paddingX );
		Get( geometry, "padding_vertical", paddingY );
	}
	if( document.HasMember( "notification_position" ))
	{
		Get( document["notification_position"], "x", notificationX );
		Get( document["notification_position"], "y", notificationY );
	}
	if( document.HasMember( "render" ))
	{
		const rapidjson::Value &render = document["render"];
		std::optional<hud_color_t> color;
		Get( render, "text_color", textColor, fileName, errors );
		Get( render, "notification_text_color", notificationColor, fileName, errors );
		Get( render, "frame_color", frameColor, fileName, errors );
		Get( render, "background_color", color, fileName, errors );
		background = color.value_or( background );
		Get( render, "background_alpha", backgroundAlpha );
		Get( render, "background_additive", backgroundAdditive );
		Get( render, "frame_alpha", frameAlpha );
		Get( render, "frame_additive", frameAdditive );
	}
	return true;
}

void CInventoryLooks::Clear()
{
	m_looks.clear();
	m_spriteAlpha = 175;
	m_textAlpha = 225;
	for( const char *name : { "item_antidote", "item_radiation", "item_adrenaline" } )
	{
		inventory_look_t &look = m_looks[name];
		look.sprite = name;
		look.showInJournal = false;
		look.showCountWhenOne = true;
	}
}

bool CInventoryLooks::Read( std::string_view text, std::string_view fileName, config::ErrorList &errors )
{
	rapidjson::Document document;
	if( !config::ParseJson( document, text, INVENTORY_SCHEMA, fileName, errors ))
		return false;

	Get( document, "default_sprite_alpha", m_spriteAlpha );
	Get( document, "sprite_alpha", m_spriteAlpha );
	Get( document, "text_alpha", m_textAlpha );
	for( const char *list : { "items", "special_items" } )
	{
		if( !document.HasMember( list ))
			continue;
		for( const auto &member : document[list].GetObject( ))
		{
			inventory_look_t &look = m_looks[member.name.GetString( )];
			if( look.sprite.empty() || ( member.value.HasMember( "sprite" ) && member.value["sprite"].IsNull( )))
				look.sprite = member.name.GetString();
			Get( member.value, "sprite", look.sprite );
			Get( member.value, "color", look.color, fileName, errors );
			Get( member.value, "alpha", look.alpha );
			Get( member.value, "show_in_history", look.showInHistory );
			Get( member.value, "show_in_journal", look.showInJournal );
			Get( member.value, "show_count_when_one", look.showCountWhenOne );
			std::string place;
			Get( member.value, "position", place );
			if( !place.empty( ))
				look.place = place == "topright" ? inventory_place_t::TopRight : place == "bottom" ? inventory_place_t::Bottom
					: place == "hide" ? inventory_place_t::Hide : inventory_place_t::TopLeft;
		}
	}
	return true;
}

const inventory_look_t *CInventoryLooks::Find( std::string_view item ) const
{
	const auto it = m_looks.find( item );
	return it != m_looks.end() ? &it->second : nullptr;
}
