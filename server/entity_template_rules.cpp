/*
 * Rules of the entity templates, see entity_template_rules.h
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "entity_template_rules.h"

const char *DAMAGE_RULE_SCHEMA = R"({
	"type": "object",
	"properties": {
		"conditions": {
			"type": "object",
			"properties": {
				"dmg_type": { "type": ["string", "array"] },
				"dmg_type_match": { "enum": ["one", "all"] },
				"dmg": { "type": "string" },
				"inflictor": { "$ref": "#/definitions/filter" },
				"attacker": { "$ref": "#/definitions/filter" },
				"self": { "$ref": "#/definitions/filter" }
			},
			"additionalProperties": false
		},
		"modifier": {
			"type": "object",
			"properties": {
				"dmg": { "type": "string" },
				"dmg_min_threshold": { "type": "number" },
				"skip_damage": { "type": "boolean" }
			},
			"additionalProperties": false
		}
	},
	"additionalProperties": false
})";

const char *CHILD_SCHEMA = R"({
	"type": "object",
	"properties": {
		"classname": { "type": "string", "minLength": 1 },
		"chance": { "type": "number", "minimum": 0 },
		"parameters": { "type": "object", "additionalProperties": { "type": ["string", "number"] } }
	},
	"additionalProperties": false
})";

const char *SKILL_SCHEMA = R"({ "type": "object", "additionalProperties": { "type": ["number", "string", "array", "object"] } })";

namespace
{
	const std::pair<const char *, int> DAMAGE_TYPES[] =
	{
		{ "generic", DMG_GENERIC }, { "crush", DMG_CRUSH }, { "bullet", DMG_BULLET }, { "slash", DMG_SLASH },
		{ "burn", DMG_BURN }, { "freeze", DMG_FREEZE }, { "fall", DMG_FALL }, { "blast", DMG_BLAST },
		{ "club", DMG_CLUB }, { "shock", DMG_SHOCK }, { "sonic", DMG_SONIC }, { "energybeam", DMG_ENERGYBEAM },
		{ "drown", DMG_DROWN }, { "paralyze", DMG_PARALYZE }, { "nervegas", DMG_NERVEGAS }, { "poison", DMG_POISON },
		{ "radiation", DMG_RADIATION }, { "acid", DMG_ACID }, { "slowburn", DMG_SLOWBURN }, { "slowfreeze", DMG_SLOWFREEZE },
		{ "mortar", DMG_MORTAR },
	};

	bool ReadType( const rapidjson::Value &value, int &types )
	{
		if( !value.IsString( ))
			return false;
		for( const auto &type : DAMAGE_TYPES )
		{
			if( !Q_stricmp( type.first, value.GetString( )))
			{
				types |= type.second;
				return true;
			}
		}
		return false;
	}

	std::string ReadFilter( const rapidjson::Value &value, std::optional<damage_filter_t> &result )
	{
		damage_filter_t filter;
		for( const auto &member : value.GetObject( ))
		{
			const rapidjson::Value &item = member.value;
			if( FStrEq( member.name.GetString(), "negate" ) && item.IsBool( ))
				filter.negate = item.GetBool();
			else if( FStrEq( member.name.GetString(), "classname" ) && item.IsString( ))
				filter.classnames.push_back( item.GetString( ));
			else if( FStrEq( member.name.GetString(), "classname" ) && item.IsArray( ))
			{
				for( const auto &name : item.GetArray( ))
				{
					if( name.IsString( ))
						filter.classnames.push_back( name.GetString( ));
				}
			}
			else return std::string( "a filter cannot use \"" ) + member.name.GetString() + "\" yet";
		}
		result = std::move( filter );
		return {};
	}

	bool Matches( const damage_filter_t &filter, entvars_t *pev, const CBaseEntity *self )
	{
		bool found = filter.classnames.empty();
		for( const std::string &name : filter.classnames )
			found |= pev && FStrEq( STRING( pev->classname ), !Q_stricmp( name.c_str(), "same" ) ? STRING( self->pev->classname ) : name.c_str( ));
		return found != filter.negate;
	}

	bool Applies( const damage_rule_t &rule, CBaseEntity *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float damage, int bits )
	{
		if( rule.types && ( rule.allTypes ? ( bits & rule.types ) != rule.types : !( bits & rule.types )))
			return false;
		if( rule.compare == "<" && !( damage < rule.compareWith )) return false;
		if( rule.compare == "<=" && !( damage <= rule.compareWith )) return false;
		if( rule.compare == ">" && !( damage > rule.compareWith )) return false;
		if( rule.compare == ">=" && !( damage >= rule.compareWith )) return false;
		return ( !rule.inflictor || Matches( *rule.inflictor, pevInflictor, self )) &&
			( !rule.attacker || Matches( *rule.attacker, pevAttacker, self )) &&
			( !rule.self || Matches( *rule.self, self->pev, self ));
	}
}

std::string ReadDamageRule( const rapidjson::Value &value, damage_rule_t &rule )
{
	if( value.HasMember( "conditions" ))
	{
		const rapidjson::Value &conditions = value["conditions"];
		if( conditions.HasMember( "dmg_type" ))
		{
			const rapidjson::Value &type = conditions["dmg_type"];
			bool known = true;
			if( type.IsArray( ))
			{
				for( const auto &item : type.GetArray( ))
					known &= ReadType( item, rule.types );
			}
			else known = ReadType( type, rule.types );
			if( !known )
				return "unknown \"dmg_type\"";
		}
		rule.allTypes = conditions.HasMember( "dmg_type_match" ) && FStrEq( conditions["dmg_type_match"].GetString(), "all" );
		if( conditions.HasMember( "dmg" ))
		{
			const char *text = conditions["dmg"].GetString();
			if( *text != '<' && *text != '>' )
				return "\"dmg\" of the conditions starts with <, <=, > or >=";
			const int length = text[1] == '=' ? 2 : 1;
			rule.compare.assign( text, length );
			rule.compareWith = Q_atof( text + length );
		}
		const std::pair<const char *, std::optional<damage_filter_t> *> filters[] =
			{ { "inflictor", &rule.inflictor }, { "attacker", &rule.attacker }, { "self", &rule.self } };
		for( const auto &[key, filter] : filters )
		{
			if( !conditions.HasMember( key ))
				continue;
			const std::string message = ReadFilter( conditions[key], *filter );
			if( !message.empty( ))
				return message;
		}
	}

	if( value.HasMember( "modifier" ))
	{
		const rapidjson::Value &modifier = value["modifier"];
		if( modifier.HasMember( "dmg" ))
		{
			const char *text = modifier["dmg"].GetString();
			switch( *text )
			{
			case '=': rule.change = damage_rule_t::Change::Set; break;
			case '*': rule.change = damage_rule_t::Change::Factor; break;
			case '-': rule.change = damage_rule_t::Change::Subtract; break;
			case '+': rule.change = damage_rule_t::Change::Add; break;
			default: return "\"dmg\" of the modifier starts with =, *, - or +";
			}
			rule.useHealth = FStrEq( text + 1, "health" );
			rule.amount = Q_atof( text + 1 );
		}
		if( modifier.HasMember( "dmg_min_threshold" ))
			rule.minimum = modifier["dmg_min_threshold"].GetFloat();
		if( modifier.HasMember( "skip_damage" ))
			rule.skip = modifier["skip_damage"].GetBool();
	}
	return {};
}

std::string ReadTemplateSkill( const rapidjson::Value &value, template_skill_t &skill )
{
	const char *wrong = "must be a number, a range, three of them for the skill levels, \"*factor\" or the name of a skill value";
	if( value.IsString( ))
	{
		const char *text = value.GetString();
		if( *text == '*' )
			skill.factor = Q_atof( text + 1 );
		else skill.other = text;
		return *text && ( *text != '*' || skill.factor > 0.0f ) ? "" : wrong;
	}

	const bool perSkill = value.IsArray() && value.Size() == 3;
	for( int i = 0; i < 3; i++ )
	{
		const rapidjson::Value &item = perSkill ? value[i] : value;
		float min, max;
		if( item.IsNumber( ))
			min = max = item.GetFloat();
		else if( item.IsArray() && item.Size() == 2 && item[0].IsNumber() && item[1].IsNumber( ))
			min = item[0].GetFloat(), max = item[1].GetFloat();
		else if( item.IsObject() && item.HasMember( "min" ) && item.HasMember( "max" ) && item["min"].IsNumber() && item["max"].IsNumber( ))
			min = item["min"].GetFloat(), max = item["max"].GetFloat();
		else return wrong;
		skill.ranges[i] = std::make_pair( min, max );
	}
	return {};
}

void ReadTemplateChild( const rapidjson::Value &value, template_child_t &child )
{
	if( value.HasMember( "classname" ))
		child.classname = value["classname"].GetString();
	if( value.HasMember( "chance" ))
		child.chance = value["chance"].GetFloat();
	if( !value.HasMember( "parameters" ))
		return;
	for( const auto &member : value["parameters"].GetObject( ))
	{
		const rapidjson::Value &item = member.value;
		child.keys.emplace_back( member.name.GetString(), item.IsString() ? item.GetString() :
			item.IsInt() ? std::to_string( item.GetInt( )) : std::to_string( item.GetDouble( )));
	}
}

bool ApplyDamageRules( const std::vector<damage_rule_t> &rules, CBaseEntity *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float &damage, int bitsDamageType )
{
	for( const damage_rule_t &rule : rules )
	{
		if( !Applies( rule, self, pevInflictor, pevAttacker, damage, bitsDamageType ))
			continue;
		if( rule.skip )
			return false;

		const float before = damage;
		const float amount = rule.useHealth ? self->pev->health : rule.amount;
		switch( rule.change )
		{
		case damage_rule_t::Change::Set: damage = amount; break;
		case damage_rule_t::Change::Factor: damage *= amount; break;
		case damage_rule_t::Change::Subtract: damage -= amount; break;
		case damage_rule_t::Change::Add: damage += amount; break;
		default: break;
		}
		if( damage < before && damage <= rule.minimum )
			damage = Q_min( before, rule.minimum );
		return true;
	}
	return true;
}
