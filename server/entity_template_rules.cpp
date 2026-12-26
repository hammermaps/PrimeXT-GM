/*
 * Rules of the entity templates, see entity_template_rules.h
 * Copyright (C) 2026 PrimeXT contributors
 * Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
 * Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
 * SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
 */
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "entity_template_rules.h"
#include <algorithm>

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
				"self": { "$ref": "#/definitions/filter" },
				"attack_affinity": { "type": "array", "items": { "enum": ["enemy", "friendly", "neutral", "self"] } }
			},
			"additionalProperties": false
		},
		"modifier": {
			"type": "object",
			"properties": {
				"dmg": { "type": "string" },
				"dmg_min_threshold": { "type": "number" },
				"skip_damage": { "type": "boolean" },
				"gib": { "enum": ["always", "never", "normal"] }
			},
			"additionalProperties": false
		}
	},
	"additionalProperties": false
})";

// used twice in the schema of a trace_attack rule
#define EFFECTS_SCHEMA R"({
			"type": "object",
			"properties": {
				"ricochet": {
					"type": "object",
					"properties": {
						"chance": { "type": "number" },
						"scale": { "type": ["number", "array", "object", "string"] },
						"certain_on_new_frame": { "type": "boolean" }
					},
					"additionalProperties": false
				},
				"tracer": {
					"type": "object",
					"properties": {
						"chance": { "type": "number" },
						"variance": { "type": "number" },
						"certain_on_new_frame": { "type": "boolean" }
					},
					"additionalProperties": false
				}
			},
			"additionalProperties": false
		})"

const char *TRACE_RULE_SCHEMA = R"({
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
				"self": { "$ref": "#/definitions/filter" },
				"attack_affinity": { "type": "array", "items": { "enum": ["enemy", "friendly", "neutral", "self"] } },
				"hitgroup": { "type": ["integer", "string", "array"] },
				"invert_hitgroup_check": { "type": "boolean" }
			},
			"additionalProperties": false
		},
		"modifier": {
			"type": "object",
			"properties": {
				"dmg": { "type": "string" },
				"dmg_min_threshold": { "type": "number" },
				"skip_damage": { "type": "boolean" },
				"no_blood": { "type": "boolean" },
				"gib": { "enum": ["always", "never", "normal"] },
				"hitgroup": { "type": ["integer", "string"] }
			},
			"additionalProperties": false
		},
		"effects": )" EFFECTS_SCHEMA R"(,
		"threshold_effects": )" EFFECTS_SCHEMA R"(
	},
	"additionalProperties": false
})";

const char *PAIN_SCHEMA = R"({
	"type": "object",
	"properties": {
		"delay": { "type": ["number", "array", "object"] },
		"chance": { "type": "number" },
		"lower_bound_dmg": { "type": "number" },
		"allow_when_dying": { "type": "boolean" }
	},
	"additionalProperties": false
})";

const char *REGENERATION_SCHEMA = R"({
	"type": "object",
	"properties": {
		"interval": { "type": "number" },
		"health_per_update": { "type": "number" },
		"health_fraction_limit": { "type": "number" },
		"delay_after_hurt": { "type": "number" },
		"resource_type": { "type": ["string", "array"] },
		"play_sprite": { "type": "boolean" },
		"particles_per_update": { "type": "integer", "minimum": 0, "maximum": 32 },
		"particles_fade_time": { "type": "number" },
		"beams_per_update": { "type": "integer", "minimum": 0, "maximum": 16 },
		"health_fraction_combat_trigger": { "type": "number" },
		"health_fraction_noncombat_trigger": { "type": "number" },
		"cooldown": { "type": "number" },
		"sequence": { "type": "string" },
		"early_finish": { "type": "boolean" }
	},
	"additionalProperties": false
})";

const char *SHIELD_SCHEMA = R"({
	"type": "object",
	"properties": {
		"armor": { "type": ["number", "string", "array", "object"] },
		"absorption": { "type": ["number", "string", "array", "object"] },
		"reserve": { "type": ["number", "string", "array", "object"] },
		"render_shield": { "type": "boolean" },
		"render_impact_debris": { "type": "boolean" },
		"render_impact_particles": { "type": "boolean" },
		"recharge": {
			"type": "object",
			"properties": {
				"delay_after_hurt": { "type": "number" },
				"interval": { "type": "number" },
				"armor_per_update": { "type": "number" }
			},
			"additionalProperties": false
		},
		"take_damage": {
			"type": "array",
			"items": {
				"type": "object",
				"properties": { "conditions": { "type": "object" }, "dmg_factor": { "type": "number" } },
				"additionalProperties": false
			}
		}
	},
	"required": ["armor"],
	"additionalProperties": false
})";

const char *CLOAK_SCHEMA = R"({
	"type": "object",
	"properties": {
		"ability": { "type": ["number", "string", "array", "object"] },
		"opacity": { "type": ["number", "string", "array", "object"] },
		"cloak_speed": { "type": "integer", "minimum": 1 },
		"uncloak_speed": { "type": "integer", "minimum": 1 },
		"cloak_when": { "type": "array", "items": { "enum": ["moving", "standing", "attacking", "reloading", "not_on_ground", "on_ground", "has_no_enemy", "has_enemy", "taking_damage", "hopping"] } },
		"uncloak_when": { "type": "array", "items": { "enum": ["moving", "standing", "attacking", "reloading", "not_on_ground", "on_ground", "has_no_enemy", "has_enemy", "taking_damage", "hopping"] } }
	},
	"additionalProperties": false
})";

// an item of a list: the class name or an object
#define TEMPLATE_ITEM_PROPERTIES \
	"\"classname\": { \"type\": \"string\", \"minLength\": 1 }, \"ent_template\": { \"type\": \"string\" }"
#define LOOT_LIST "{ \"type\": \"array\", \"items\": { \"anyOf\": [ { \"type\": \"string\", \"minLength\": 1 }, { \"type\": \"object\", " \
	"\"properties\": { " TEMPLATE_ITEM_PROPERTIES ", \"pickup_name\": { \"type\": \"string\" }, \"chance\": { \"type\": \"number\" }, " \
	"\"weight\": { \"type\": \"number\", \"minimum\": 0 } }, \"required\": [\"classname\"], \"additionalProperties\": false } ] } }"

const char *LOOT_SCHEMA = "{ \"anyOf\": [ " LOOT_LIST ", { \"type\": \"object\", \"properties\": { \"items\": " LOOT_LIST ", "
	"\"max_weight\": { \"type\": \"number\" } }, \"required\": [\"items\"], \"additionalProperties\": false } ] }";

const char *EQUIPMENT_SCHEMA = "{ \"type\": \"array\", \"items\": { \"type\": \"object\", \"properties\": { " TEMPLATE_ITEM_PROPERTIES
	", \"weapons\": { \"type\": \"integer\" }, \"weapons_match\": { \"enum\": [\"one\", \"all\", \"none\", \"exact\"] }, "
	"\"at_position\": { \"enum\": [\"gun\", \"body\"] } }, \"required\": [\"classname\"], \"additionalProperties\": false } }";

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

int ReadTemplateHitgroup( const rapidjson::Value &value )
{
	static const char *const NAMES[] = { "generic", "head", "chest", "stomach", "left_arm", "right_arm", "left_leg", "right_leg" };
	if( value.IsInt( ))
		return value.GetInt();
	for( int i = 0; value.IsString() && i < 8; i++ )
	{
		std::string name = value.GetString();
		std::replace( name.begin(), name.end(), ' ', '_' );
		if( !Q_stricmp( name.c_str(), NAMES[i] ))
			return i;
	}
	return -1;
}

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
			else if( FStrEq( member.name.GetString(), "body" ) && item.IsObject() && item.HasMember( "bodygroup" ) && item["bodygroup"].IsInt( ))
			{
				filter.bodygroup = item["bodygroup"].GetInt();
				if( item.HasMember( "submodel" ) && item["submodel"].IsInt( ))
					filter.submodel = item["submodel"].GetInt();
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
		if( filter.bodygroup >= 0 )	// monsters only, they are animating
			found &= static_cast<CBaseAnimating *>( const_cast<CBaseEntity *>( self ))->GetBodygroup( filter.bodygroup ) == filter.submodel;
		return found != filter.negate;
	}

	void ReadEffects( const rapidjson::Value &value, hit_effects_t &effects )
	{
		if( value.HasMember( "ricochet" ))
		{
			const rapidjson::Value &ricochet = value["ricochet"];
			effects.ricochetChance = ricochet.HasMember( "chance" ) ? ricochet["chance"].GetFloat() : 0.0f;
			if( ricochet.HasMember( "certain_on_new_frame" ))
				effects.ricochetCertain = ricochet["certain_on_new_frame"].GetBool();
			if( ricochet.HasMember( "scale" ))
			{
				const rapidjson::Value &scale = ricochet["scale"];
				float *range = effects.ricochetScale;
				if( scale.IsNumber( ))
					range[0] = range[1] = scale.GetFloat();
				else if( scale.IsArray() && scale.Size() == 2 && scale[0].IsNumber() && scale[1].IsNumber( ))
					range[0] = scale[0].GetFloat(), range[1] = scale[1].GetFloat();
				else if( scale.IsObject() && scale.HasMember( "min" ) && scale.HasMember( "max" ) && scale["min"].IsNumber() && scale["max"].IsNumber( ))
					range[0] = scale["min"].GetFloat(), range[1] = scale["max"].GetFloat();
			}
		}
		if( value.HasMember( "tracer" ))
		{
			const rapidjson::Value &tracer = value["tracer"];
			effects.tracerChance = tracer.HasMember( "chance" ) ? tracer["chance"].GetFloat() : 1.0f;
			if( tracer.HasMember( "variance" ))
				effects.tracerVariance = tracer["variance"].GetFloat();
			if( tracer.HasMember( "certain_on_new_frame" ))
				effects.tracerCertain = tracer["certain_on_new_frame"].GetBool();
		}
	}

	void ShowHit( const hit_effects_t &effects, CBaseEntity *self, const Vector &direction, const TraceResult *ptr )
	{
		const bool newFrame = self->pev->dmgtime != gpGlobals->time;
		bool used = false;
		const auto happens = [&]( float chance, bool certain )
		{
			if( chance < 0.0f )
				return false;
			if( certain && newFrame )
				return used = true;
			return chance >= 1.0f || ( chance > 0.0f && RANDOM_FLOAT( 0.0f, 1.0f ) <= chance );
		};

		if( happens( effects.ricochetChance, effects.ricochetCertain ))
			UTIL_Ricochet( ptr->vecEndPos, RANDOM_FLOAT( effects.ricochetScale[0], effects.ricochetScale[1] ));
		if( happens( effects.tracerChance, effects.tracerCertain ))
		{
			const float variance = effects.tracerVariance;
			Vector back = direction;
			back.x += RANDOM_FLOAT( -variance, variance );
			back.y += RANDOM_FLOAT( -variance, variance );
			back.z += RANDOM_FLOAT( -variance, variance );
			const Vector end = ptr->vecEndPos - back * 512.0f;
			MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, ptr->vecEndPos );
				WRITE_BYTE( TE_TRACER );
				WRITE_COORD( ptr->vecEndPos.x );
				WRITE_COORD( ptr->vecEndPos.y );
				WRITE_COORD( ptr->vecEndPos.z );
				WRITE_COORD( end.x );
				WRITE_COORD( end.y );
				WRITE_COORD( end.z );
			MESSAGE_END();
		}
		if( used )
			self->pev->dmgtime = gpGlobals->time;
	}

	// false: the damage is skipped
	bool Change( const damage_rule_t &rule, CBaseEntity *self, float &damage, bool &reachedMinimum )
	{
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
		reachedMinimum = damage < before && damage <= rule.minimum;
		if( reachedMinimum )
			damage = Q_min( before, rule.minimum );
		return true;
	}

	// how the one with the template and the attacker stand to each other
	bool HasAffinity( int affinity, CBaseEntity *self, entvars_t *pevAttacker )
	{
		CBaseEntity *attacker = pevAttacker ? CBaseEntity::Instance( pevAttacker ) : nullptr;
		if( attacker == self )
			return ( affinity & damage_rule_t::AFFINITY_SELF ) != 0;
		CBaseMonster *own = self->MyMonsterPointer();
		CBaseMonster *other = attacker ? attacker->MyMonsterPointer() : nullptr;
		if( !own || !other )
			return ( affinity & damage_rule_t::AFFINITY_NEUTRAL ) != 0;
		const int to = own->IRelationship( attacker ), from = other->IRelationship( self );
		if( to >= R_DL || from >= R_DL )
			return ( affinity & damage_rule_t::AFFINITY_ENEMY ) != 0;
		if( to == R_AL || from == R_AL )
			return ( affinity & damage_rule_t::AFFINITY_FRIENDLY ) != 0;
		return ( affinity & damage_rule_t::AFFINITY_NEUTRAL ) != 0;
	}

	bool Applies( const damage_rule_t &rule, CBaseEntity *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float damage, int bits )
	{
		if( rule.affinity && !HasAffinity( rule.affinity, self, pevAttacker ))
			return false;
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
		if( conditions.HasMember( "hitgroup" ))
		{
			const rapidjson::Value &hitgroup = conditions["hitgroup"];
			if( hitgroup.IsArray( ))
			{
				for( const auto &item : hitgroup.GetArray( ))
					rule.hitgroups.push_back( ReadTemplateHitgroup( item ));
			}
			else rule.hitgroups.push_back( ReadTemplateHitgroup( hitgroup ));
			if( std::find( rule.hitgroups.begin(), rule.hitgroups.end(), -1 ) != rule.hitgroups.end( ))
				return "unknown \"hitgroup\"";
		}
		if( conditions.HasMember( "attack_affinity" ))
		{
			for( const auto &item : conditions["attack_affinity"].GetArray( ))
			{
				const char *text = item.IsString() ? item.GetString() : "";
				if( !Q_stricmp( text, "enemy" )) rule.affinity |= damage_rule_t::AFFINITY_ENEMY;
				else if( !Q_stricmp( text, "friendly" )) rule.affinity |= damage_rule_t::AFFINITY_FRIENDLY;
				else if( !Q_stricmp( text, "neutral" )) rule.affinity |= damage_rule_t::AFFINITY_NEUTRAL;
				else if( !Q_stricmp( text, "self" )) rule.affinity |= damage_rule_t::AFFINITY_SELF;
				else return "unknown \"attack_affinity\"";
			}
		}
		rule.invertHitgroups = conditions.HasMember( "invert_hitgroup_check" ) && conditions["invert_hitgroup_check"].GetBool();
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
		if( modifier.HasMember( "no_blood" ))
			rule.noBlood = modifier["no_blood"].GetBool();
		if( modifier.HasMember( "gib" ))
		{
			const char *text = modifier["gib"].GetString();
			rule.gib = !Q_stricmp( text, "always" ) ? DMG_ALWAYSGIB : !Q_stricmp( text, "never" ) ? DMG_NEVERGIB : 0;
		}
		if( modifier.HasMember( "skip_damage" ))
			rule.skip = modifier["skip_damage"].GetBool();
		if( modifier.HasMember( "hitgroup" ) && ( rule.newHitgroup = ReadTemplateHitgroup( modifier["hitgroup"] )) < 0 )
			return "unknown \"hitgroup\"";
	}
	if( value.HasMember( "effects" ))
		ReadEffects( value["effects"], rule.effects );
	if( value.HasMember( "threshold_effects" ))
		ReadEffects( value["threshold_effects"], rule.thresholdEffects );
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

void ReadTemplatePain( const rapidjson::Value &value, template_pain_t &pain )
{
	if( value.HasMember( "delay" ))
	{
		const rapidjson::Value &delay = value["delay"];
		if( delay.IsNumber( ))
			pain.delay[0] = pain.delay[1] = delay.GetFloat();
		else if( delay.IsArray() && delay.Size() == 2 && delay[0].IsNumber() && delay[1].IsNumber( ))
			pain.delay[0] = delay[0].GetFloat(), pain.delay[1] = delay[1].GetFloat();
		else if( delay.IsObject() && delay.HasMember( "min" ) && delay.HasMember( "max" ) && delay["min"].IsNumber() && delay["max"].IsNumber( ))
			pain.delay[0] = delay["min"].GetFloat(), pain.delay[1] = delay["max"].GetFloat();
	}
	if( value.HasMember( "chance" ))
		pain.chance = value["chance"].GetFloat();
	if( value.HasMember( "lower_bound_dmg" ))
		pain.lowerBound = value["lower_bound_dmg"].GetFloat();
	if( value.HasMember( "allow_when_dying" ))
		pain.whenDying = value["allow_when_dying"].GetBool();
}

void ReadTemplateRegeneration( const rapidjson::Value &value, template_regeneration_t &regeneration )
{
	const std::pair<const char *, float *> values[] =
	{
		{ "interval", &regeneration.interval }, { "health_per_update", &regeneration.health },
		{ "health_fraction_limit", &regeneration.limit }, { "delay_after_hurt", &regeneration.delayAfterHurt },
		{ "health_fraction_combat_trigger", &regeneration.combatTrigger },
		{ "health_fraction_noncombat_trigger", &regeneration.nonCombatTrigger }, { "cooldown", &regeneration.cooldown },
	};
	for( const auto &[key, result] : values )
	{
		if( value.HasMember( key ))
			*result = value[key].GetFloat();
	}
	if( value.HasMember( "resource_type" ))
	{
		int count = 0;
		auto add = [&]( const rapidjson::Value &item )
		{
			if( count >= 2 || !item.IsString( ))
				return;
			if( FStrEq( item.GetString(), "standard" ))
				regeneration.resources[count++] = template_regeneration_t::RESOURCE_STANDARD;
			else if( FStrEq( item.GetString(), "native" ))
				regeneration.resources[count++] = template_regeneration_t::RESOURCE_NATIVE;
		};
		const rapidjson::Value &type = value["resource_type"];
		if( type.IsArray( ))
		{
			for( const auto &item : type.GetArray( ))
				add( item );
		}
		else add( type );
	}
	if( value.HasMember( "particles_fade_time" ))
		regeneration.particlesFade = value["particles_fade_time"].GetFloat();
	if( value.HasMember( "play_sprite" ))
		regeneration.sprite = value["play_sprite"].GetBool();
	if( value.HasMember( "particles_per_update" ))
		regeneration.particles = value["particles_per_update"].GetInt();
	if( value.HasMember( "beams_per_update" ))
		regeneration.beams = value["beams_per_update"].GetInt();
	if( value.HasMember( "sequence" ))
		regeneration.sequence = value["sequence"].GetString();
	if( value.HasMember( "early_finish" ))
		regeneration.earlyFinish = value["early_finish"].GetBool();
}

std::string ReadTemplateMelee( const rapidjson::Value &value, template_melee_t &melee )
{
	if( !value.IsObject( ))
		return "an attack is an object";
	if( value.HasMember( "distance" ) && value["distance"].IsNumber( ))
		melee.distance = value["distance"].GetFloat();
	if( value.HasMember( "height" ))
	{
		const rapidjson::Value &height = value["height"];
		melee.heightIsFactor = height.IsString() && *height.GetString() == '*';
		if( melee.heightIsFactor )
			melee.height = Q_atof( height.GetString() + 1 );
		else if( height.IsNumber( ))
			melee.height = height.GetFloat();
		else
			return "\"height\" is a number or \"*factor\"";
	}
	const auto readVector = []( const rapidjson::Value &object, const char *x, const char *y, const char *z )
	{
		Vector result( 0, 0, 0 );
		const char *keys[3] = { x, y, z };
		for( int i = 0; i < 3; i++ )
		{
			if( object.HasMember( keys[i] ) && object[keys[i]].IsNumber( ))
				result[i] = object[keys[i]].GetFloat();
		}
		return result;
	};
	if( value.HasMember( "punchangle" ) && value["punchangle"].IsObject( ))
		melee.punch = readVector( value["punchangle"], "pitch", "yaw", "roll" );
	if( value.HasMember( "knock" ) && value["knock"].IsObject( ))
	{
		const rapidjson::Value &knock = value["knock"];
		melee.knock = readVector( knock, "forward", "right", "up" );
		melee.knockPlayerOnly = knock.HasMember( "player_only" ) && knock["player_only"].IsBool() && knock["player_only"].GetBool();
	}
	if( value.HasMember( "damage_info" ) && value["damage_info"].IsObject( ))
	{
		const rapidjson::Value &info = value["damage_info"];
		if( info.HasMember( "damage" ))
		{
			const std::string message = ReadTemplateSkill( info["damage"], melee.damage.emplace( ));
			if( !message.empty( ))
				return "\"damage\" " + message;
		}
		if( info.HasMember( "type" ))
		{
			const rapidjson::Value &type = info["type"];
			bool known = true;
			if( type.IsArray( ))
			{
				for( const auto &item : type.GetArray( ))
					known &= ReadType( item, melee.types );
			}
			else known = ReadType( type, melee.types );
			if( !known )
				return "unknown damage \"type\"";
		}
		melee.replaceTypes = info.HasMember( "type_policy" ) && info["type_policy"].IsString() && FStrEq( info["type_policy"].GetString(), "replace" );
	}
	return {};
}

std::string ReadTemplateShield( const rapidjson::Value &value, template_shield_t &shield )
{
	std::string message = ReadTemplateSkill( value["armor"], shield.armor );
	if( !message.empty( ))
		return "\"armor\" " + message;
	const std::pair<const char *, std::optional<template_skill_t> *> optional[] =
		{ { "absorption", &shield.absorption }, { "reserve", &shield.reserve } };
	for( const auto &[key, result] : optional )
	{
		if( !value.HasMember( key ))
			continue;
		message = ReadTemplateSkill( value[key], result->emplace( ));
		if( !message.empty( ))
			return "\"" + std::string( key ) + "\" " + message;
	}
	if( value.HasMember( "render_shield" ))
		shield.render = value["render_shield"].GetBool();
	if( value.HasMember( "render_impact_debris" ))
		shield.debris = value["render_impact_debris"].GetBool();
	if( value.HasMember( "recharge" ))
	{
		const rapidjson::Value &recharge = value["recharge"];
		const std::pair<const char *, float *> values[] =
		{
			{ "delay_after_hurt", &shield.delayAfterHurt }, { "interval", &shield.interval },
			{ "armor_per_update", &shield.perUpdate },
		};
		for( const auto &[key, result] : values )
		{
			if( recharge.HasMember( key ))
				*result = recharge[key].GetFloat();
		}
	}
	if( value.HasMember( "take_damage" ))
	{
		for( const auto &item : value["take_damage"].GetArray( ))
		{
			damage_rule_t rule;
			message = ReadDamageRule( item, rule );
			if( !message.empty( ))
				return "\"take_damage\": " + message;
			if( item.HasMember( "dmg_factor" ))
			{
				rule.change = damage_rule_t::Change::Factor;
				rule.amount = item["dmg_factor"].GetFloat();
			}
			shield.rules.push_back( std::move( rule ));
		}
	}
	return {};
}

static template_child_t ReadTemplateItem( const rapidjson::Value &value )
{
	template_child_t item;
	if( value.IsString( ))
	{
		item.classname = value.GetString();
		return item;
	}
	item.classname = value["classname"].GetString();
	if( value.HasMember( "chance" ))
		item.chance = value["chance"].GetFloat();
	if( value.HasMember( "ent_template" ))
		item.keys.emplace_back( "ent_template", value["ent_template"].GetString( ));
	if( value.HasMember( "pickup_name" ))
		item.keys.emplace_back( "netname", value["pickup_name"].GetString( ));
	return item;
}

void ReadTemplateLoot( const rapidjson::Value &value, template_loot_t &loot )
{
	const rapidjson::Value &items = value.IsArray() ? value : value["items"];
	for( const auto &item : items.GetArray( ))
	{
		const float weight = item.IsObject() && item.HasMember( "weight" ) ? item["weight"].GetFloat() : 1.0f;
		loot.items.emplace_back( ReadTemplateItem( item ), weight );
	}
	if( value.IsObject() && value.HasMember( "max_weight" ))
		loot.maxWeight = value["max_weight"].GetFloat();
}

void ReadTemplateEquipment( const rapidjson::Value &value, std::vector<template_equipment_t> &equipment )
{
	using Match = template_equipment_t::Match;
	const std::pair<const char *, Match> matches[] =
		{ { "one", Match::One }, { "all", Match::All }, { "none", Match::None }, { "exact", Match::Exact } };
	for( const auto &item : value.GetArray( ))
	{
		template_equipment_t entry;
		entry.item = ReadTemplateItem( item );
		if( item.HasMember( "weapons" ))
			entry.weapons = item["weapons"].GetInt();
		for( const auto &[name, match] : matches )
		{
			if( item.HasMember( "weapons_match" ) && FStrEq( item["weapons_match"].GetString(), name ))
				entry.match = match;
		}
		entry.atBody = item.HasMember( "at_position" ) && FStrEq( item["at_position"].GetString(), "body" );
		equipment.push_back( std::move( entry ));
	}
}

std::string ReadTemplateCloak( const rapidjson::Value &value, template_cloak_t &cloak )
{
	const std::pair<const char *, std::optional<template_skill_t> *> values[] =
		{ { "ability", &cloak.ability }, { "opacity", &cloak.opacity } };
	for( const auto &[key, result] : values )
	{
		if( !value.HasMember( key ))
			continue;
		const std::string message = ReadTemplateSkill( value[key], result->emplace( ));
		if( !message.empty( ))
			return "\"" + std::string( key ) + "\" " + message;
	}
	if( value.HasMember( "cloak_speed" ))
		cloak.speed = value["cloak_speed"].GetInt();
	if( value.HasMember( "uncloak_speed" ))
		cloak.uncloakSpeed = value["uncloak_speed"].GetInt();

	// in the order of the CLOAK_* bits, from the second one on
	static const char *const names[] = { "moving", "standing", "attacking", "reloading", "not_on_ground", "on_ground",
		"has_no_enemy", "has_enemy", "taking_damage", "hopping" };
	for( const char *key : { "uncloak_when", "cloak_when" } )	// the last one wins
	{
		if( !value.HasMember( key ))
			continue;
		cloak.conditions = FStrEq( key, "uncloak_when" ) ? CLOAK_UNCLOAK : 0;
		for( const auto &item : value[key].GetArray( ))
		{
			for( int i = 0; i < static_cast<int>( ARRAYSIZE( names )); i++ )
			{
				if( FStrEq( item.GetString(), names[i] ))
					cloak.conditions |= CLOAK_MOVING << i;
			}
		}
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

bool ApplyDamageRules( const std::vector<damage_rule_t> &rules, CBaseEntity *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float &damage, int &bitsDamageType )
{
	for( const damage_rule_t &rule : rules )
	{
		bool reachedMinimum;
		if( Applies( rule, self, pevInflictor, pevAttacker, damage, bitsDamageType ))
		{
			bitsDamageType |= rule.gib;
			return Change( rule, self, damage, reachedMinimum );
		}
	}
	return true;
}

bool ApplyTraceRules( const std::vector<damage_rule_t> &rules, CBaseEntity *self, entvars_t *pevAttacker, float &damage, const Vector &direction, TraceResult *ptr, int &bitsDamageType, bool &noBlood )
{
	for( const damage_rule_t &rule : rules )
	{
		if( !rule.hitgroups.empty( ))
		{
			const bool listed = std::find( rule.hitgroups.begin(), rule.hitgroups.end(), ptr->iHitgroup ) != rule.hitgroups.end();
			if( listed == rule.invertHitgroups )
				continue;
		}
		// the game doesn't know the inflictor of a hit, it is the attacker
		if( !Applies( rule, self, pevAttacker, pevAttacker, damage, bitsDamageType ))
			continue;

		bool reachedMinimum = false;
		const bool hurts = Change( rule, self, damage, reachedMinimum );
		bitsDamageType |= rule.gib;
		noBlood = rule.noBlood;
		if( rule.newHitgroup >= 0 )
			ptr->iHitgroup = rule.newHitgroup;
		ShowHit( rule.effects, self, direction, ptr );
		if( reachedMinimum )
			ShowHit( rule.thresholdEffects, self, direction, ptr );
		return hurts;
	}
	return true;
}
