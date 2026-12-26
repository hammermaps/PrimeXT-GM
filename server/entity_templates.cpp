/*
 * Templates of entities, see entity_templates.h
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "client.h"
#include "monsters/talkmonster.h"
#include "filesystem_utils.h"
#include "entity_sounds.h"
#include "entity_templates.h"
#include <tuple>
#include "entity_template_rules.h"
#include "skill_values.h"
#include "visuals.h"
#include "entities/beam.h"
#include <algorithm>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include "grapple_target.h"
#include "soundent.h"

static const char *TEMPLATES_FILE = "templates/entities.json";

// no sound of its own, a map or template gives it one
static const sound_script_default_t cloakSoundScript = { "Cloaking.Start", CHAN_STATIC, {} };

// the effects of one step of regeneration, off without the keys of the template
struct regen_look_t
{
	visual_default_t	sprite, particle, beam;
	sound_script_default_t	sound;
};

static regen_look_t RegenLook( const char *sprite, const char *particle, const char *beam, const char *sound )
{
	return {
		visual_default_t( sprite ).Model( "sprites/ballsmoke.spr" ).RenderMode( kRenderTransAdd ).Color( 255, 255, 255 )
			.Alpha( 200 ).Framerate( 10.0f ).Scale( 1.0f ),
		visual_default_t( particle ).Model( "sprites/glow02.spr" ).RenderMode( kRenderTransAdd ).Color( 255, 255, 255 )
			.Alpha( 255 ).Scale( 0.2f ).Life( 1.0f ),
		visual_default_t( beam ).Model( "sprites/laserbeam.spr" ).Color( 255, 255, 255 ).Alpha( 255 ).Beam( 12, 0, 0 ).Life( 1.0f ),
		{ sound, CHAN_STATIC, {} },
	};
}

static const regen_look_t passiveLook = RegenLook( "PassiveRegen.Sprite", "PassiveRegen.Particle", "PassiveRegen.Beam", "PassiveRegen.Update" );
static const regen_look_t activeLook = RegenLook( "ActiveRegen.Sprite", "ActiveRegen.Particle", "ActiveRegen.Beam", "ActiveRegen.Update" );

static const visual_default_t shieldRenderVisual = visual_default_t( "PowerShield.Render" )
	.RenderFx( kRenderFxGlowShell ).Color( 0, 255, 0 ).Alpha( 10 ).Life( 0.5f );
static const visual_default_t shieldDebrisVisual = visual_default_t( "PowerShield.Debris" )
	.Model( "sprites/flare3.spr" ).RenderMode( kRenderGlow ).RenderFx( kRenderFxNoDissipation ).Alpha( 200 ).Scale( 0.5f ).Life( 0.2f );

namespace
{
	using NameMap = std::map<std::string, std::string, config::NoCase>;

	struct box_t
	{
		Vector	mins, maxs;
	};

	struct template_health_t
	{
		std::string	skill;		// name of a skill value or
		visual_range_t	values[3] = { 0.0f, 0.0f, 0.0f };	// for easy, medium and hard
	};

	struct entity_template_t
	{
		std::string	ownVisual, gibVisual;	// names in g_visuals
		std::string	speechPrefix;
		std::optional<int>	classify, blood;
		std::optional<float>	fieldOfView;
		std::optional<template_health_t>	health;
		std::optional<box_t>	size;
		std::optional<int>	chaseFailed;	// CHASE_FAILED_*
		NameMap		visuals, soundScripts, sounds;
		std::vector<std::string>	precachedSounds, precachedScripts;
		std::vector<damage_rule_t>	takeDamage, traceAttack;
		template_skills_t	skills;
		std::optional<template_pain_t>	pain;
		std::optional<template_regeneration_t>	regeneration, activeRegeneration;
		std::optional<template_skill_t>	regenerationResource;
		std::optional<template_shield_t>	shield;
		std::optional<template_cloak_t>	cloak;
		std::optional<template_loot_t>	loot;
		std::optional<std::vector<template_equipment_t>>	equipment;	// an empty list drops nothing
		std::vector<template_child_t>	children;
		// "soundmask": what the monster hears
		enum class Hearing { Keep, Replace, Add, Remove };
		Hearing		hearing = Hearing::Keep;
		int		soundMask = 0;
		// "squad_capability" and "open_door_capability", empty: as the class does
		std::optional<bool>	squad, squadDeny, squadOtherClass, squadSameClass, squadSameTemplate, openDoors;
		std::optional<box_t>	collisionBox;
		std::optional<int>	grappleSize;
		std::string		displayName;
		std::vector<std::pair<int, int>>	hitgroupBlood;	// hit group and color
		std::vector<template_gib_t>	gibs;		// "gib_disposition"
		std::map<int, template_melee_t>	melee;		// "trace_hull_attacks" by animation event
		// "check_melee_attack1" and "2": from where on the monster attacks
		std::optional<float>	checkDistance[2], checkDot[2];
		// "leap_attack"
		std::optional<template_skill_t>	leapDamage;
		std::optional<float>	leapSpeed, leapHeight;
		std::optional<Vector>	leapPunch;
	};

	struct named_value_t
	{
		const char	*name;
		int		value;
	};

	const named_value_t CLASSES[] =
	{
		{ "None", CLASS_NONE }, { "Machine", CLASS_MACHINE }, { "Player", CLASS_PLAYER },
		{ "Human Passive", CLASS_HUMAN_PASSIVE }, { "Human Military", CLASS_HUMAN_MILITARY },
		{ "Alien Military", CLASS_ALIEN_MILITARY }, { "Alien Passive", CLASS_ALIEN_PASSIVE },
		{ "Alien Monster", CLASS_ALIEN_MONSTER }, { "Alien Prey", CLASS_ALIEN_PREY },
		{ "Alien Predator", CLASS_ALIEN_PREDATOR }, { "Insect", CLASS_INSECT }, { "Player Ally", CLASS_PLAYER_ALLY },
		{ "Player Bioweapon", CLASS_PLAYER_BIOWEAPON }, { "Alien Bioweapon", CLASS_ALIEN_BIOWEAPON },
		{ "Race X Predator", CLASS_RACEX_PREDATOR }, { "Race X Shock", CLASS_RACEX_SHOCK }, { "Race X", CLASS_RACEX_SHOCK },
		{ "Player Ally Military", CLASS_PLAYER_ALLY_MILITARY }, { "Ally Military", CLASS_PLAYER_ALLY_MILITARY },
		{ "Human Blackops", CLASS_HUMAN_BLACKOPS }, { "Blackops", CLASS_HUMAN_BLACKOPS },
		{ "Snark", CLASS_SNARK }, { "Gargantua", CLASS_GARGANTUA },
	};

	// colors of the palette of the engine
	const named_value_t BLOOD[] =
	{
		{ "red", BLOOD_COLOR_RED }, { "yellow", BLOOD_COLOR_YELLOW }, { "no", DONT_BLEED },
		{ "darkred", 70 }, { "brightyellow", 192 }, { "green", 244 }, { "white", 12 }, { "grey", 5 }, { "gray", 5 },
		{ "brown", 26 }, { "olive", 59 }, { "greygreen", 178 }, { "graygreen", 178 }, { "orange", 92 }, { "goldish", 106 },
		{ "peach", 124 }, { "magenta", 145 }, { "tan", 161 }, { "blue", 210 }, { "darkblue", 214 }, { "bluish", 43 },
	};

	struct named_box_t
	{
		const char	*name;
		box_t		box;
	};

	const named_box_t SIZES[] =
	{
		{ "snark", { Vector( -4, -4, 0 ), Vector( 4, 4, 8 ) } },
		{ "headcrab", { Vector( -12, -12, 0 ), Vector( 12, 12, 24 ) } },
		{ "small", { Vector( -16, -16, 0 ), Vector( 16, 16, 36 ) } },
		{ "human", { Vector( -16, -16, 0 ), Vector( 16, 16, 72 ) } },
		{ "large", { Vector( -32, -32, 0 ), Vector( 32, 32, 64 ) } },
		{ "item", { Vector( -16, -16, 0 ), Vector( 16, 16, 16 ) } },
		{ "small_item", { Vector( -12, -12, 0 ), Vector( 12, 12, 12 ) } },
		{ "sodacan", { Vector( -8, -8, 0 ), Vector( 8, 8, 8 ) } },
	};

	// Known properties of halflife-featureful that this game doesn't have yet are left out with a message.
	const char *SCHEMA = R"({
		"type": "object",
		"definitions": {
			"replacements": { "type": "object", "additionalProperties": { "type": ["string", "object"] } },
			"names": { "type": "array", "items": { "type": "string", "minLength": 1, "maxLength": 63 } },
			"point": { "type": "array", "items": { "type": "number" }, "minItems": 3, "maxItems": 3 }
		},
		"additionalProperties": {
			"type": "object",
			"properties": {
				"inherits": { "type": "string", "minLength": 1 },
				"own_visual": { "type": ["string", "object"] },
				"gib_visual": { "type": ["string", "object"] },
				"classify": { "type": "string" },
				"npc_behavior": {
					"type": "object",
					"properties": { "chase_enemy_failed": { "enum": ["fail", "retreat", "wander", "retreat_or_wander"] } }
				},
				"health": { "type": ["number", "string", "array", "object"] },
				"size": {
					"type": ["string", "object"],
					"properties": { "mins": { "$ref": "#/definitions/point" }, "maxs": { "$ref": "#/definitions/point" } },
					"required": ["mins", "maxs"], "additionalProperties": false
				},
				"blood": { "type": ["string", "object"], "properties": {
					"color": { "type": "string" },
					"by_hitgroup": { "type": "array", "items": { "type": "object",
						"properties": { "color": { "type": "string" }, "hitgroup": { "type": ["integer", "string"] } },
						"required": ["color", "hitgroup"] } } } },
				"trace_hull_attacks": { "type": "object" },
				"check_melee_attack1": { "type": "object", "properties": { "distance": { "type": "number" }, "dot": { "type": "number" } }, "additionalProperties": false },
				"check_melee_attack2": { "type": "object", "properties": { "distance": { "type": "number" }, "dot": { "type": "number" } }, "additionalProperties": false },
				"leap_attack": { "type": "object" },
				"gib_disposition": { "type": "array", "items": { "type": "object", "properties": {
					"count": { "type": "integer", "minimum": 0, "maximum": 32 },
					"body": { "type": "integer", "minimum": 0 }, "min_body": { "type": "integer", "minimum": 0 }, "max_body": { "type": "integer", "minimum": 0 },
					"visual": { "type": ["string", "object"] }, "position": { "enum": ["box", "head"] },
					"fly_away": { "enum": ["directed", "random"] }, "throw_at_player_chance": { "type": "number" }, "blood": { "type": "string" } },
					"additionalProperties": false } },
				"soundmask": { "type": ["array", "object"], "properties": {
					"sounds": { "type": "array", "items": { "type": "string" } }, "op": { "enum": ["replace", "add", "remove"] } } },
				"squad_capability": { "type": ["boolean", "object"] },
				"open_door_capability": { "type": "boolean" },
				"collision_box": { "type": "object",
					"properties": { "mins": { "$ref": "#/definitions/point" }, "maxs": { "$ref": "#/definitions/point" } },
					"required": ["mins", "maxs"] },
				"size_for_grapple": { "enum": ["no", "small", "medium", "large", "fixed"] },
				"displayname": { "type": "string" },
				"field_of_view": { "type": ["number", "string"], "minimum": -1, "maximum": 1 },
				"visuals": { "$ref": "#/definitions/replacements" },
				"soundscripts": { "$ref": "#/definitions/replacements" },
				"sound_replacement": { "type": "object", "additionalProperties": { "type": "string", "minLength": 1, "maxLength": 63 } },
				"precached_sounds": { "$ref": "#/definitions/names" },
				"precached_soundscripts": { "$ref": "#/definitions/names" },
				"speech_prefix": { "type": "string", "minLength": 1, "maxLength": 15 },
				"take_damage": { "type": "array", "items": { "type": "object" } },
				"trace_attack": { "type": "array", "items": { "type": "object" } },
				"skill": { "type": "object" },
				"pain": { "type": "object" },
				"passive_regeneration": { "type": "object" },
				"children": { "type": ["object", "array"] }
			}
		}
	})";

	const char *SUPPORTED[] =
	{
		"inherits", "own_visual", "gib_visual", "classify", "health", "size", "blood", "field_of_view", "visuals", "soundscripts",
		"sound_replacement", "precached_sounds", "precached_soundscripts", "speech_prefix", "npc_behavior", "take_damage", "trace_attack", "pain", "passive_regeneration", "active_regeneration", "regeneration_resource", "power_shield", "cloaking", "loot_drop", "equipment_drop", "skill",
		"children",
		"trace_hull_attacks", "check_melee_attack1", "check_melee_attack2", "leap_attack", "gib_disposition", "soundmask", "squad_capability", "open_door_capability", "collision_box", "size_for_grapple", "displayname",
	};

	std::map<std::string, entity_template_t, config::NoCase> g_templates;
	config::ErrorList g_templateErrors;
	CBaseEntity *g_currentEntity;

	template<size_t N>
	std::optional<int> FindValue( const named_value_t ( &list )[N], const char *name )
	{
		for( const named_value_t &entry : list )
		{
			if( !Q_stricmp( entry.name, name ))
				return entry.value;
		}
		return std::nullopt;
	}

	class TemplateReader
	{
	public:
		TemplateReader( const rapidjson::Document &document, const char *fileName ) : m_document( document ), m_fileName( fileName ) {}

		void ReadAll()
		{
			for( const auto &member : m_document.GetObject( ))
				Read( member.name.GetString( ));
			if( !m_unsupported.empty( ))
			{
				std::string names;
				for( const std::string &name : m_unsupported )
					names += ( names.empty() ? "" : ", " ) + name;
				ALERT( at_warning, "%s: not supported and ignored: %s\n", m_fileName, names.c_str( ));
			}
		}

	private:
		void Report( const std::string &name, const std::string &message )
		{
			g_templateErrors.Add( m_fileName, 0, "\"" + name + "\": " + message );
		}

		const entity_template_t *Read( const std::string &name )
		{
			const auto known = g_templates.find( name );
			if( known != g_templates.end( ))
				return &known->second;
			const auto member = m_document.FindMember( name.c_str( ));
			if( member == m_document.MemberEnd( ))
				return nullptr;
			if( !m_open.insert( name ).second )
			{
				Report( name, "inherits from itself" );
				return nullptr;
			}

			entity_template_t result;
			const rapidjson::Value &value = member->value;
			if( value.HasMember( "inherits" ))
			{
				const std::string base = value["inherits"].GetString();
				if( const entity_template_t *parent = Read( base ))
					result = *parent;
				else
					Report( name, "cannot inherit from \"" + base + "\"" );
			}
			ReadValues( name, value, result );
			m_open.erase( name );
			return &g_templates.emplace( name, std::move( result )).first->second;
		}

		// a name of the other file, or an object that gets an own name
		std::string ReadVisual( const std::string &owner, const std::string &key, const rapidjson::Value &value )
		{
			if( value.IsString( ))
			{
				if( !g_visuals.Find( value.GetString( )))
					Report( owner, "there is no visual \"" + std::string( value.GetString( )) + "\" in templates/visuals.json" );
				return value.GetString();
			}
			const std::string name = owner + "#" + key;
			g_visuals.Read( config::WrapJson( name, value ), m_fileName, g_templateErrors );
			return name;
		}

		void ReadHealth( const std::string &name, const rapidjson::Value &value, entity_template_t &result )
		{
			template_health_t health;
			bool valid = true;
			if( value.IsString() && SkillValue_Exists( value.GetString( )))
				health.skill = value.GetString();
			else
			{
				const bool perSkill = value.IsArray() && value.Size() == 3;
				for( int i = 0; i < 3; i++ )
					valid &= ReadRange( perSkill ? value[i] : value, health.values[i] );
			}
			if( valid )
				result.health = health;
			else
				Report( name, "\"health\" must be a number, a range, three of them for the skill levels, or the name of a skill value" );
		}

		static bool ReadRange( const rapidjson::Value &value, visual_range_t &range )
		{
			if( value.IsArray() && ( value.Size() != 2 || !value[0].IsNumber() || !value[1].IsNumber( )))
				return false;
			if( value.IsObject() && !( value.HasMember( "min" ) && value.HasMember( "max" ) && value["min"].IsNumber() && value["max"].IsNumber( )))
				return false;
			if( !value.IsNumber() && !value.IsArray() && !value.IsObject() && !value.IsString( ))
				return false;
			return config::ParseRange( value, 1.0f, 1000000.0f, range.min, range.max );
		}

		void ReadValues( const std::string &name, const rapidjson::Value &value, entity_template_t &result )
		{
			for( const auto &member : value.GetObject( ))
			{
				const std::string key = member.name.GetString();
				if( std::find( std::begin( SUPPORTED ), std::end( SUPPORTED ), key ) == std::end( SUPPORTED ))
					m_unsupported.insert( key );
			}

			if( value.HasMember( "own_visual" ))
				result.ownVisual = ReadVisual( name, "own_visual", value["own_visual"] );
			if( value.HasMember( "gib_visual" ))
				result.gibVisual = ReadVisual( name, "gib_visual", value["gib_visual"] );
			if( value.HasMember( "speech_prefix" ))
				result.speechPrefix = value["speech_prefix"].GetString();
			if( value.HasMember( "health" ))
				ReadHealth( name, value["health"], result );

			if( value.HasMember( "npc_behavior" ))
			{
				static const named_value_t POLICIES[] =
				{
					{ "fail", CHASE_FAILED_FAIL }, { "retreat", CHASE_FAILED_RETREAT },
					{ "wander", CHASE_FAILED_WANDER }, { "retreat_or_wander", CHASE_FAILED_RETREAT_OR_WANDER },
				};
				for( const auto &member : value["npc_behavior"].GetObject( ))
				{
					if( FStrEq( member.name.GetString(), "chase_enemy_failed" ))
						result.chaseFailed = FindValue( POLICIES, member.value.GetString( ));
					else
						m_unsupported.insert( std::string( "npc_behavior/" ) + member.name.GetString( ));
				}
			}
			if( value.HasMember( "classify" ))
			{
				const char *text = value["classify"].GetString();
				if( const auto classify = FindValue( CLASSES, text ))
					result.classify = classify;
				else
					Report( name, "\"classify\": there is no class \"" + std::string( text ) + "\"" );
			}
			if( value.HasMember( "blood" ))
			{
				const rapidjson::Value &blood = value["blood"];
				if( blood.IsObject() && blood.HasMember( "by_hitgroup" ))
				{
					result.hitgroupBlood.clear();
					for( const auto &item : blood["by_hitgroup"].GetArray( ))
					{
						const int group = ReadTemplateHitgroup( item["hitgroup"] );
						const auto color = FindValue( BLOOD, item["color"].GetString( ));
						if( group >= 0 && color )
							result.hitgroupBlood.emplace_back( group, *color );
						else
							Report( name, "\"blood\": unknown hit group or color in \"by_hitgroup\"" );
					}
				}
				const char *text = blood.IsString() ? blood.GetString() : blood.HasMember( "color" ) ? blood["color"].GetString() : nullptr;
				if( text )
				{
					if( const auto color = FindValue( BLOOD, text ))
						result.blood = color;
					else
						Report( name, "\"blood\": there is no color \"" + std::string( text ) + "\"" );
				}
			}
			if( value.HasMember( "trace_hull_attacks" ))
			{
				for( const auto &member : value["trace_hull_attacks"].GetObject( ))
				{
					const int event = Q_atoi( member.name.GetString( ));
					template_melee_t melee;
					const std::string message = ReadTemplateMelee( member.value, melee );
					if( event <= 0 )
						Report( name, "\"trace_hull_attacks\": the names are numbers of animation events" );
					else if( !message.empty( ))
						Report( name, "\"trace_hull_attacks\": " + message );
					else
						result.melee[event] = std::move( melee );
				}
			}
			for( int attack = 0; attack < 2; attack++ )
			{
				const char *key = attack ? "check_melee_attack2" : "check_melee_attack1";
				if( !value.HasMember( key ))
					continue;
				if( value[key].HasMember( "distance" )) result.checkDistance[attack] = value[key]["distance"].GetFloat();
				if( value[key].HasMember( "dot" )) result.checkDot[attack] = value[key]["dot"].GetFloat();
			}
			if( value.HasMember( "leap_attack" ))
				ReadLeap( name, value["leap_attack"], result );
			if( value.HasMember( "gib_disposition" ))
				ReadGibs( name, value["gib_disposition"], result );
			if( value.HasMember( "soundmask" ))
				ReadSoundMask( name, value["soundmask"], result );
			if( value.HasMember( "squad_capability" ))
			{
				const rapidjson::Value &squad = value["squad_capability"];
				if( squad.IsBool( ))
					result.squad = squad.GetBool();
				else
				{
					const std::pair<const char *, std::optional<bool> entity_template_t::*> keys[] =
					{
						{ "can_recruit", &entity_template_t::squad }, { "deny_recruiting", &entity_template_t::squadDeny },
						{ "allow_different_classification", &entity_template_t::squadOtherClass },
						{ "require_same_classname", &entity_template_t::squadSameClass },
						{ "require_same_ent_template", &entity_template_t::squadSameTemplate },
					};
					for( const auto &key : keys )
					{
						if( squad.HasMember( key.first ) && squad[key.first].IsBool( ))
							result.*key.second = squad[key.first].GetBool();
					}
				}
			}
			if( value.HasMember( "open_door_capability" ))
				result.openDoors = value["open_door_capability"].GetBool();
			if( value.HasMember( "collision_box" ))
			{
				const rapidjson::Value &box = value["collision_box"];
				box_t result_box;
				for( int i = 0; i < 3; i++ )
				{
					result_box.mins[i] = box["mins"][i].GetFloat();
					result_box.maxs[i] = box["maxs"][i].GetFloat();
				}
				result.collisionBox = result_box;
			}
			if( value.HasMember( "size_for_grapple" ))
			{
				static const named_value_t SIZES_FOR_GRAPPLE[] =
				{
					{ "no", GRAPPLE_NOT_A_TARGET }, { "small", GRAPPLE_SMALL }, { "medium", GRAPPLE_MEDIUM },
					{ "large", GRAPPLE_LARGE }, { "fixed", GRAPPLE_FIXED },
				};
				result.grappleSize = FindValue( SIZES_FOR_GRAPPLE, value["size_for_grapple"].GetString( ));
			}
			if( value.HasMember( "displayname" ))
				result.displayName = value["displayname"].GetString();
			if( value.HasMember( "field_of_view" ))
				ReadFieldOfView( name, value["field_of_view"], result );
			if( value.HasMember( "size" ))
				ReadSize( name, value["size"], result );

			if( value.HasMember( "visuals" ))
			{
				for( const auto &member : value["visuals"].GetObject( ))
					result.visuals[member.name.GetString( )] = ReadVisual( name, member.name.GetString(), member.value );
			}
			if( value.HasMember( "soundscripts" ))
			{
				for( const auto &member : value["soundscripts"].GetObject( ))
				{
					const std::string script = member.name.GetString();
					if( member.value.IsString( ))
						result.soundScripts[script] = member.value.GetString();
					else
					{
						const std::string own = name + "#" + script;
						SoundScripts_Read( config::WrapJson( own, member.value ), m_fileName, g_templateErrors );
						result.soundScripts[script] = own;
					}
				}
			}
			if( value.HasMember( "sound_replacement" ))
			{
				for( const auto &member : value["sound_replacement"].GetObject( ))
					result.sounds[member.name.GetString( )] = member.value.GetString();
			}
			ReadNames( value, "precached_sounds", result.precachedSounds );
			ReadNames( value, "precached_soundscripts", result.precachedScripts );
			ReadRules( name, value, result );
		}

		// the parts with own schemas, see entity_template_rules.h
		bool Check( const std::string &name, const char *key, const rapidjson::Value &value, const char *schema )
		{
			rapidjson::Document document;
			const std::string text = config::WrapJson( "value", value ), prefix = std::string( "{ \"type\": \"object\", \"properties\": { \"value\": " ) +
				schema + " }, \"definitions\": { \"filter\": { \"type\": \"object\" } } }";
			const size_t known = g_templateErrors.Messages().size();
			const bool valid = config::ParseJson( document, text, prefix.c_str(), m_fileName, g_templateErrors );
			if( !valid && g_templateErrors.Messages().size() > known )
				Report( name, std::string( "\"" ) + key + "\" is wrong, see the message before" );
			return valid;
		}

		void ReadRules( const std::string &name, const rapidjson::Value &value, entity_template_t &result )
		{
			const std::tuple<const char *, std::vector<damage_rule_t> *, const char *> lists[] =
			{
				{ "take_damage", &result.takeDamage, DAMAGE_RULE_SCHEMA },
				{ "trace_attack", &result.traceAttack, TRACE_RULE_SCHEMA },
			};
			for( const auto &[key, rules, schema] : lists )
			{
				if( !value.HasMember( key ))
					continue;
				rules->clear();
				for( const auto &item : value[key].GetArray( ))
				{
					damage_rule_t rule;
					if( !Check( name, key, item, schema ))
						continue;
					const std::string message = ReadDamageRule( item, rule );
					if( message.empty( ))
						rules->push_back( std::move( rule ));
					else Report( name, "\"" + std::string( key ) + "\": " + message );
				}
			}
			if( value.HasMember( "pain" ) && Check( name, "pain", value["pain"], PAIN_SCHEMA ))
				ReadTemplatePain( value["pain"], result.pain.emplace( ));
			if( value.HasMember( "passive_regeneration" ) &&
				Check( name, "passive_regeneration", value["passive_regeneration"], REGENERATION_SCHEMA ))
				ReadTemplateRegeneration( value["passive_regeneration"], result.regeneration.emplace( ));
			if( value.HasMember( "active_regeneration" ) &&
				Check( name, "active_regeneration", value["active_regeneration"], REGENERATION_SCHEMA ))
				ReadTemplateRegeneration( value["active_regeneration"], result.activeRegeneration.emplace( ));
			if( value.HasMember( "regeneration_resource" ) && value["regeneration_resource"].IsObject() &&
				value["regeneration_resource"].HasMember( "amount" ))
			{
				const std::string message = ReadTemplateSkill( value["regeneration_resource"]["amount"], result.regenerationResource.emplace( ));
				if( !message.empty( ))
				{
					Report( name, "\"regeneration_resource\": \"amount\" " + message );
					result.regenerationResource.reset();
				}
			}
			if( value.HasMember( "power_shield" ) && Check( name, "power_shield", value["power_shield"], SHIELD_SCHEMA ))
			{
				const std::string message = ReadTemplateShield( value["power_shield"], result.shield.emplace( ));
				if( !message.empty( ))
				{
					Report( name, "\"power_shield\": " + message );
					result.shield.reset();
				}
			}
			if( value.HasMember( "cloaking" ) && Check( name, "cloaking", value["cloaking"], CLOAK_SCHEMA ))
			{
				const std::string message = ReadTemplateCloak( value["cloaking"], result.cloak.emplace( ));
				if( !message.empty( ))
				{
					Report( name, "\"cloaking\": " + message );
					result.cloak.reset();
				}
			}
			// Check() wraps the value in an object, "anyOf" works there
			if( value.HasMember( "loot_drop" ) && Check( name, "loot_drop", value["loot_drop"], LOOT_SCHEMA ))
			{
				result.loot.emplace();
				ReadTemplateLoot( value["loot_drop"], *result.loot );
			}
			if( value.HasMember( "equipment_drop" ) && Check( name, "equipment_drop", value["equipment_drop"], EQUIPMENT_SCHEMA ))
			{
				result.equipment.emplace();
				ReadTemplateEquipment( value["equipment_drop"], *result.equipment );
			}
			if( value.HasMember( "skill" ))
			{
				for( const auto &member : value["skill"].GetObject( ))
				{
					const char *key = member.name.GetString();
					template_skill_t skill;
					const std::string message = ReadTemplateSkill( member.value, skill );
					if( message.empty( ))
						result.skills[Q_strnicmp( key, "sk_", 3 ) ? key : key + 3] = skill;
					else Report( name, "\"skill\": \"" + std::string( key ) + "\" " + message );
				}
			}
			if( value.HasMember( "children" ))
			{
				result.children.clear();
				const rapidjson::Value &children = value["children"];
				auto add = [&]( const rapidjson::Value &item )
				{
					if( !Check( name, "children", item, CHILD_SCHEMA ))
						return;
					result.children.emplace_back();
					ReadTemplateChild( item, result.children.back( ));
				};
				if( children.IsArray( ))
				{
					for( const auto &item : children.GetArray( ))
						add( item );
				}
				else add( children );
			}
		}

		static void ReadNames( const rapidjson::Value &value, const char *key, std::vector<std::string> &names )
		{
			if( !value.HasMember( key ))
				return;
			for( const auto &item : value[key].GetArray( ))
				names.push_back( item.GetString( ));
		}

		void ReadLeap( const std::string &name, const rapidjson::Value &value, entity_template_t &result )
		{
			// damage, punchangle are written like those of a melee attack
			template_melee_t attack;
			const std::string message = ReadTemplateMelee( value, attack );
			if( !message.empty( ))
				Report( name, "\"leap_attack\": " + message );
			if( attack.damage ) result.leapDamage = attack.damage;
			if( attack.punch ) result.leapPunch = attack.punch;
			for( const auto &member : value.GetObject( ))
			{
				const char *key = member.name.GetString();
				if( FStrEq( key, "max_jump_speed" ) && member.value.IsNumber( ))
					result.leapSpeed = member.value.GetFloat();
				else if( FStrEq( key, "max_jump_height" ) && member.value.IsNumber( ))
					result.leapHeight = member.value.GetFloat();
				else if( !FStrEq( key, "damage_info" ) && !FStrEq( key, "punchangle" ))
					m_unsupported.insert( std::string( "leap_attack/" ) + key );
			}
		}

		void ReadGibs( const std::string &name, const rapidjson::Value &list, entity_template_t &result )
		{
			result.gibs.clear();
			for( const auto &item : list.GetArray( ))
			{
				template_gib_t gib;
				if( item.HasMember( "count" )) gib.count = item["count"].GetInt();
				if( item.HasMember( "min_body" )) gib.minBody = item["min_body"].GetInt();
				if( item.HasMember( "max_body" )) gib.maxBody = item["max_body"].GetInt();
				if( item.HasMember( "body" )) gib.minBody = gib.maxBody = item["body"].GetInt();
				if( item.HasMember( "visual" ))
					gib.visual = ReadVisual( name, "gib" + std::to_string( result.gibs.size( )), item["visual"] );
				gib.atHead = item.HasMember( "position" ) && FStrEq( item["position"].GetString(), "head" );
				gib.randomFlight = item.HasMember( "fly_away" ) && FStrEq( item["fly_away"].GetString(), "random" );
				if( item.HasMember( "throw_at_player_chance" ))
					gib.atPlayerChance = item["throw_at_player_chance"].GetFloat();
				if( item.HasMember( "blood" ))
				{
					if( const auto color = FindValue( BLOOD, item["blood"].GetString( )))
						gib.blood = *color;
					else
						Report( name, "\"gib_disposition\": unknown blood color" );
				}
				result.gibs.push_back( std::move( gib ));
			}
		}

		void ReadSoundMask( const std::string &name, const rapidjson::Value &value, entity_template_t &result )
		{
			static const named_value_t SOUNDS[] =
			{
				{ "combat", bits_SOUND_COMBAT }, { "world", bits_SOUND_WORLD }, { "player", bits_SOUND_PLAYER },
				{ "carrion", bits_SOUND_CARCASS }, { "carcass", bits_SOUND_CARCASS }, { "meat", bits_SOUND_MEAT },
				{ "danger", bits_SOUND_DANGER }, { "garbage", bits_SOUND_GARBAGE },
			};
			const rapidjson::Value *list = value.IsArray() ? &value : value.HasMember( "sounds" ) ? &value["sounds"] : nullptr;
			result.soundMask = 0;
			if( list )
			{
				for( const auto &item : list->GetArray( ))
				{
					if( const auto bit = item.IsString() ? FindValue( SOUNDS, item.GetString( )) : std::nullopt )
						result.soundMask |= *bit;
					else
						Report( name, "\"soundmask\": unknown kind of sound" );
				}
			}
			const std::string op = value.IsObject() && value.HasMember( "op" ) ? value["op"].GetString() : "replace";
			result.hearing = op == "add" ? entity_template_t::Hearing::Add : op == "remove" ?
				entity_template_t::Hearing::Remove : entity_template_t::Hearing::Replace;
		}

		void ReadFieldOfView( const std::string &name, const rapidjson::Value &value, entity_template_t &result )
		{
			if( value.IsNumber( ))
			{
				result.fieldOfView = value.GetFloat();
				return;
			}
			const std::pair<const char *, float> presets[] =
				{ { "full", -1.0f }, { "wide", -0.7f }, { "average", 0.2f }, { "tunnel", 0.5f }, { "narrow", 0.7f } };
			for( const auto &preset : presets )
			{
				if( !Q_stricmp( preset.first, value.GetString( )))
					result.fieldOfView = preset.second;
			}
			if( !result.fieldOfView )
				Report( name, "\"field_of_view\" must be a number from -1 to 1, \"full\", \"wide\", \"average\", \"tunnel\" or \"narrow\"" );
		}

		void ReadSize( const std::string &name, const rapidjson::Value &value, entity_template_t &result )
		{
			if( value.IsObject( ))
			{
				box_t box;
				for( int i = 0; i < 3; i++ )
				{
					box.mins[i] = value["mins"][i].GetFloat();
					box.maxs[i] = value["maxs"][i].GetFloat();
				}
				if( box.mins.x <= box.maxs.x && box.mins.y <= box.maxs.y && box.mins.z <= box.maxs.z )
					result.size = box;
				else
					Report( name, "\"size\": \"mins\" is greater than \"maxs\"" );
				return;
			}
			for( const named_box_t &preset : SIZES )
			{
				if( !Q_stricmp( preset.name, value.GetString( )))
				{
					result.size = preset.box;
					return;
				}
			}
			Report( name, "\"size\": there is no size \"" + std::string( value.GetString( )) + "\"" );
		}

		const rapidjson::Document	&m_document;
		const char	*m_fileName;
		std::set<std::string>	m_open;		// to find loops
		std::set<std::string>	m_unsupported;
	};

	const entity_template_t *Find( string_t name )
	{
		if( g_templates.empty() || FStringNull( name ))
			return nullptr;
		const auto it = g_templates.find( std::string_view( STRING( name )));
		return it != g_templates.end() ? &it->second : nullptr;
	}

	const entity_template_t *TemplateOf( const CBaseEntity *entity )
	{
		if( !entity || g_templates.empty() || entity->TemplateIsForChildren( ))
			return nullptr;
		return !FStringNull( entity->m_iszTemplate ) ? Find( entity->m_iszTemplate ) : Find( entity->pev->classname );
	}

	const std::string *Lookup( const CBaseEntity *entity, NameMap entity_template_t::*list, const char *name )
	{
		if( !entity || g_templates.empty( ))
			return nullptr;
		const entity_template_t *creator = Find( entity->m_iszOwnerTemplate );
		if( !creator && !FNullEnt( entity->pev->owner ) && !FBitSet( entity->pev->flags, FL_MONSTER ))
			creator = TemplateOf( CBaseEntity::Instance( entity->pev->owner ));	// projectile without a call of Inherit
		for( const entity_template_t *source : { TemplateOf( entity ), creator } )
		{
			if( !source )
				continue;
			const NameMap &names = source->*list;
			const auto it = names.find( std::string_view( name ));
			if( it != names.end( ))
				return &it->second;
		}
		return nullptr;
	}

	void Cmd_DumpTemplates_f( void )
	{
		for( const auto &[name, entry] : g_templates )
		{
			std::string text = name + ":";
			if( const visual_t *own = g_visuals.Find( entry.ownVisual ); own && !own->model.empty( ))
				text += " model " + own->model;
			if( entry.classify ) text += va( " class %d", *entry.classify );
			if( entry.health ) text += entry.health->skill.empty() ? va( " health %g/%g/%g", entry.health->values[0].min, entry.health->values[1].min, entry.health->values[2].min ) : " health " + entry.health->skill;
			if( entry.blood ) text += va( " blood %d", *entry.blood );
			if( entry.fieldOfView ) text += va( " field of view %g", *entry.fieldOfView );
			if( !entry.speechPrefix.empty( )) text += " speech " + entry.speechPrefix;
			text += va( ", %d visuals, %d sound scripts, %d sounds", (int)entry.visuals.size(), (int)entry.soundScripts.size(), (int)entry.sounds.size( ));
			ALERT( at_console, "%s\n", text.c_str( ));
		}
		ALERT( at_console, "dump_templates: %d templates, %d errors in the file\n", (int)g_templates.size(), (int)g_templateErrors.Messages().size( ));
	}
}

void EntityTemplates_Init( void )
{
	g_engfuncs.pfnAddServerCommand( "dump_templates", Cmd_DumpTemplates_f );
}

void EntityTemplates_Load( void )
{
	g_templates.clear();
	g_templateErrors.Clear();

	std::vector<uint8_t> data;
	if( !fs::FileExists( TEMPLATES_FILE ) || !fs::LoadFileToBuffer( TEMPLATES_FILE, data ))
		return;

	EntityTemplates_Read( std::string_view( reinterpret_cast<const char *>( data.data( )), data.size( )), TEMPLATES_FILE );
}

void EntityTemplates_Unload( void )
{
	g_templates.clear();
}

void EntityTemplates_Read( std::string_view text, const char *fileName )
{
	const size_t known = g_templateErrors.Messages().size();
	rapidjson::Document document;
	if( config::ParseJson( document, text, SCHEMA, fileName, g_templateErrors ))
		TemplateReader( document, fileName ).ReadAll();
	for( size_t i = known; i < g_templateErrors.Messages().size(); i++ )
		ALERT( at_error, "%s\n", g_templateErrors.Messages()[i].c_str( ));
}

const config::ErrorList &EntityTemplates_Errors( void )
{
	return g_templateErrors;
}

const std::string *EntityTemplates_SoundScript( const CBaseEntity *entity, const char *name )
{
	return Lookup( entity, &entity_template_t::soundScripts, name );
}

const std::string *EntityTemplates_Visual( const CBaseEntity *entity, const char *name )
{
	return Lookup( entity, &entity_template_t::visuals, name );
}

const char *EntityTemplates_Sound( const CBaseEntity *entity, const char *sample )
{
	const std::string *sound = sample ? Lookup( entity, &entity_template_t::sounds, sample ) : nullptr;
	return sound ? sound->c_str() : sample;
}

const char *EntityTemplates_GibModel( const CBaseEntity *entity )
{
	const CBaseMonster *monster = const_cast<CBaseEntity *>( entity )->MyMonsterPointer();
	if( monster && !FStringNull( monster->m_iszGibModel ))
		return STRING( monster->m_iszGibModel );

	const entity_template_t *source = TemplateOf( entity );
	const visual_t *visual = source ? g_visuals.Find( source->gibVisual ) : nullptr;
	return visual && !visual->model.empty() ? visual->model.c_str() : nullptr;
}

int EntityTemplates_ChaseFailed( const CBaseEntity *entity )
{
	const entity_template_t *source = TemplateOf( entity );
	return source && source->chaseFailed ? *source->chaseFailed : -1;
}

void EntityTemplates_ApplyToGib( const CBaseEntity *victim, CBaseEntity *gib )
{
	if( const entity_template_t *source = TemplateOf( victim ))
		ApplyVisual( gib, g_visuals.Find( source->gibVisual ), VISUAL_MODEL );
}

static void PrecacheVariant( CBaseEntity *owner, const char *defaultClass, const template_child_t *variant );

static void PrecacheRegeneration( const template_regeneration_t &regeneration, const regen_look_t &look )
{
	if( regeneration.sprite ) CBaseEntity::PrecacheVisual( look.sprite );
	if( regeneration.particles ) CBaseEntity::PrecacheVisual( look.particle );
	if( regeneration.beams ) CBaseEntity::PrecacheVisual( look.beam );
	CBaseEntity::PrecacheSoundScript( look.sound );
}

void EntityTemplates_Precache( CBaseEntity *entity )
{
	if( !FStringNull( entity->m_iszTemplate ) && !Find( entity->m_iszTemplate ))
		ALERT( at_warning, "%s \"%s\": there is no template \"%s\"\n", entity->GetClassname(), entity->GetTargetname(), STRING( entity->m_iszTemplate ));

	const CBaseMonster *monster = entity->MyMonsterPointer();
	if( monster && !FStringNull( monster->m_iszGibModel ))
		PRECACHE_MODEL( STRING( monster->m_iszGibModel ));

	const entity_template_t *source = TemplateOf( entity );
	if( !source )
		return;

	for( const template_gib_t &gib : source->gibs )
	{
		const visual_t *visual = g_visuals.Find( gib.visual );
		if( visual && !visual->model.empty( ))
			PRECACHE_MODEL( STRING( ALLOC_STRING( visual->model.c_str( ))));
	}
	for( const std::string &name : { source->ownVisual, source->gibVisual } )
	{
		if( const visual_t *visual = g_visuals.Find( name ))
			Visuals_PrecacheModel( *visual );
	}
	for( const auto &[from, to] : source->sounds )
		UTIL_PrecacheSound( to.c_str( ));
	for( const std::string &sound : source->precachedSounds )
		UTIL_PrecacheSound( sound.c_str( ));
	for( const std::string &script : source->precachedScripts )
		CBaseEntity::PrecacheSoundScript( { script.c_str(), CHAN_AUTO, {} } );
	if( source->shield )
	{
		CBaseEntity::PrecacheVisual( shieldRenderVisual );
		CBaseEntity::PrecacheVisual( shieldDebrisVisual );
	}
	if( source->cloak )
		CBaseEntity::PrecacheSoundScript( cloakSoundScript );
	if( source->loot )
	{
		for( const auto &[item, weight] : source->loot->items )
			PrecacheVariant( entity, "", &item );
	}
	if( source->equipment )
	{
		for( const template_equipment_t &entry : *source->equipment )
			PrecacheVariant( entity, "", &entry.item );
	}
	if( source->regeneration )
		PrecacheRegeneration( *source->regeneration, passiveLook );
	if( source->activeRegeneration )
		PrecacheRegeneration( *source->activeRegeneration, activeLook );
}

static const std::string *g_projectileTemplate;

CProjectileTemplateScope::CProjectileTemplateScope( const std::string &name )
{
	g_projectileTemplate = name.empty() ? nullptr : &name;
}

CProjectileTemplateScope::~CProjectileTemplateScope()
{
	g_projectileTemplate = nullptr;
}

void EntityTemplates_Inherit( CBaseEntity *child, const CBaseEntity *owner )
{
	if( g_projectileTemplate && child && FStringNull( child->m_iszTemplate ))
		child->m_iszTemplate = ALLOC_STRING( g_projectileTemplate->c_str( ));
	if( !child || !owner || child == owner || g_templates.empty( ))
		return;
	if( owner->TemplateIsForChildren( ))
	{
		if( FStringNull( child->m_iszTemplate ))
			child->m_iszTemplate = owner->m_iszTemplate;
	}
	else if( FStringNull( child->m_iszOwnerTemplate ))
	{
		child->m_iszOwnerTemplate = !FStringNull( owner->m_iszTemplate ) ? owner->m_iszTemplate :
			Find( owner->pev->classname ) ? owner->pev->classname : owner->m_iszOwnerTemplate;
	}
}

CBaseEntity *EntityTemplates_Current( void )
{
	return g_currentEntity;
}

CTemplateScope::CTemplateScope( CBaseEntity *entity ) : m_previous( g_currentEntity )
{
	g_currentEntity = entity;
}

CTemplateScope::~CTemplateScope()
{
	g_currentEntity = m_previous;
}

// "normal" is what a factor refers to
static float PickValue( const template_skill_t &value, float normal )
{
	if( !value.other.empty( ))
		return SkillValue( value.other.c_str( ));
	if( value.factor > 0.0f )
		return normal * value.factor;
	const auto &range = *value.ranges[bound( 1, gSkillData.iSkillLevel, 3 ) - 1];
	return range.first < range.second ? RANDOM_FLOAT( range.first, range.second ) : range.first;
}

CTemplateSpawn::CTemplateSpawn( CBaseEntity *entity )
{
	EntityTemplates_Precache( entity );
	const entity_template_t *source = TemplateOf( entity );
	if( !source )
		return;

	entvars_t *pev = entity->pev;
	if( !FStringNull( pev->model )) m_keep |= VISUAL_MODEL;
	if( pev->rendermode ) m_keep |= VISUAL_RENDERMODE;
	if( pev->rendercolor != g_vecZero ) m_keep |= VISUAL_COLOR;
	if( pev->renderamt ) m_keep |= VISUAL_ALPHA;
	if( pev->renderfx ) m_keep |= VISUAL_RENDERFX;
	if( pev->scale ) m_keep |= VISUAL_SCALE;
	if( pev->framerate ) m_keep |= VISUAL_FRAMERATE;

	// most monsters use a model that is set already
	const visual_t *visual = g_visuals.Find( source->ownVisual );
	if( visual && !visual->model.empty() && !FBitSet( m_keep, VISUAL_MODEL ))
		pev->model = ALLOC_STRING( visual->model.c_str( ));

	if( source->health && pev->health == 0.0f )
	{
		const template_health_t &health = *source->health;
		pev->health = health.skill.empty() ? Q_rint( Visual_Pick( health.values[bound( 1, gSkillData.iSkillLevel, 3 ) - 1] )) : SkillValue( health.skill.c_str( ));
	}

	if( CBaseMonster *monster = entity->MyMonsterPointer( ))
	{
		if( source->classify && !monster->m_iClass )
			monster->m_iClass = *source->classify;
		CTalkMonster *talker = entity->MyTalkMonsterPointer();
		if( talker && !source->speechPrefix.empty() && FStringNull( talker->m_iszSpeakAs ))
			talker->m_iszSpeakAs = ALLOC_STRING( source->speechPrefix.c_str( ));
	}
}

void CTemplateSpawn::Finish( CBaseEntity *entity )
{
	const entity_template_t *source = TemplateOf( entity );
	if( !source || FBitSet( entity->pev->flags, FL_KILLME ))
		return;

	if( const visual_t *visual = g_visuals.Find( source->ownVisual ))
	{
		if( !visual->model.empty() && !Q_stricmp( visual->model.c_str(), entity->GetModel( )))
			m_keep |= VISUAL_MODEL;	// Spawn has used it
		ApplyVisual( entity, visual, m_keep );
	}
	if( source->size )
		UTIL_SetSize( entity->pev, source->size->mins, source->size->maxs );

	if( !source->displayName.empty() && FStringNull( entity->m_iszDisplayName ))
		entity->m_iszDisplayName = ALLOC_STRING( source->displayName.c_str( ));
	if( source->collisionBox )
		UTIL_SetOrigin( entity, entity->GetAbsOrigin( ));	// takes the box of the template

	if( CBaseMonster *monster = entity->MyMonsterPointer( ))
	{
		if( source->openDoors )
		{
			if( *source->openDoors )
				SetBits( monster->m_afCapability, bits_CAP_DOORS_GROUP );
			else
				ClearBits( monster->m_afCapability, bits_CAP_DOORS_GROUP );
		}
		if( source->squad )
		{
			if( *source->squad )
				SetBits( monster->m_afCapability, bits_CAP_SQUAD );
			else
				ClearBits( monster->m_afCapability, bits_CAP_SQUAD );
		}
		if( source->blood ) monster->m_bloodColor = *source->blood;
		if( source->fieldOfView ) monster->m_flFieldOfView = *source->fieldOfView;
		if( source->regenerationResource )
			monster->m_flRegenResource = PickValue( *source->regenerationResource, monster->pev->health );
		if( source->shield )
		{
			const float armor = PickValue( source->shield->armor, monster->pev->health );
			if( armor > 0.0f )
			{
				monster->pev->armorvalue = monster->pev->armortype = armor;
				monster->m_flShieldReserve = source->shield->reserve ? PickValue( *source->shield->reserve, armor ) : 0.0f;
			}
		}
		if( source->cloak )
		{
			const template_cloak_t &cloak = *source->cloak;
			monster->m_flUncloakedAlpha = monster->pev->rendermode == kRenderNormal ? 255.0f : monster->pev->renderamt;
			monster->m_flCloakAlpha = cloak.ability && PickValue( *cloak.ability, 1.0f ) != 0.0f ?
				( cloak.opacity ? bound( 0.0f, PickValue( *cloak.opacity, 20.0f ), 255.0f ) : 20.0f ) : -1.0f;
		}
	}
}

float EntityTemplates_Skill( const CBaseEntity *entity, const char *name )
{
	const char *key = Q_strnicmp( name, "sk_", 3 ) ? name : name + 3;
	const template_skill_t *skill = nullptr;
	if( entity && !g_templates.empty( ))
	{
		const entity_template_t *creator = Find( entity->m_iszOwnerTemplate );
		for( const entity_template_t *source : { TemplateOf( entity ), creator } )
		{
			if( !source )
				continue;
			const auto it = source->skills.find( key );
			if( it != source->skills.end( ))
			{
				skill = &it->second;
				break;
			}
		}
	}
	if( !skill )
		return SkillValue( key );
	return PickValue( *skill, skill->factor > 0.0f ? SkillValue( key ) : 0.0f );
}

// the template of a monster whose shield still holds, else NULL
static const template_shield_t *ActiveShield( CBaseMonster *self )
{
	const entity_template_t *source = TemplateOf( self );
	if( !source || !source->shield || self->pev->armorvalue <= 0.0f || self->pev->armortype <= 0.0f )
		return nullptr;
	return &*source->shield;
}

static float ShieldAbsorption( const template_shield_t &shield )
{
	const float share = shield.absorption ? PickValue( *shield.absorption, 1.0f ) : 1.0f;
	return share > 0.0f ? Q_min( share, 1.0f ) : 1.0f;
}

void EntityTemplates_ShieldTakeDamage( CBaseMonster *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float &damage, int bitsDamageType )
{
	const template_shield_t *shield = ActiveShield( self );
	if( !shield || damage <= 0.0f )
		return;

	entvars_t *pev = self->pev;
	const float absorbed = Q_min( pev->armorvalue, damage * ShieldAbsorption( *shield ));
	float cost = absorbed;
	if( !ApplyDamageRules( shield->rules, self, pevInflictor, pevAttacker, cost, bitsDamageType ))
		cost = 0.0f;
	cost = bound( 0.0f, cost, pev->armorvalue );
	pev->armorvalue -= cost;
	damage -= absorbed;
	self->m_flShieldHurt = gpGlobals->time;

	if( shield->render && pev->armorvalue > 0.0f && cost > 0.0f )
	{
		// darker the weaker the shield is
		visual_t look = *self->GetVisual( shieldRenderVisual );
		const float share = bound( 0.4f, pev->armorvalue / pev->armortype, 1.0f );
		for( int &channel : look.color )
			channel = static_cast<int>( channel * share );
		self->GlowShellOn( &look );
	}
}

bool EntityTemplates_ShieldTraceAttack( CBaseMonster *self, const Vector &point )
{
	const template_shield_t *shield = ActiveShield( self );
	if( !shield )
		return false;
	if( shield->debris )
		SendVisualSprite( point, self->GetVisual( shieldDebrisVisual ));
	// no blood while the shield takes all of the hit
	return ShieldAbsorption( *shield ) >= 1.0f;
}

static bool CloakCondition( CBaseMonster *self, int conditions )
{
	entvars_t *pev = self->pev;
	const Activity activity = self->m_Activity;
	const bool swims = FBitSet( pev->flags, FL_SWIM | FL_FLY );
	const bool moving = swims ? pev->velocity != g_vecZero || self->IsMoving() :
		activity == ACT_WALK || activity == ACT_RUN || activity == ACT_WALK_HURT || activity == ACT_RUN_HURT ||
		activity == ACT_WALK_SCARED || activity == ACT_RUN_SCARED;
	const bool attacking = activity == ACT_MELEE_ATTACK1 || activity == ACT_MELEE_ATTACK2 ||
		activity == ACT_RANGE_ATTACK1 || activity == ACT_RANGE_ATTACK2;
	const bool onGround = FBitSet( pev->flags, FL_ONGROUND );
	const bool hasEnemy = self->m_hEnemy != NULL;

	return (( conditions & CLOAK_MOVING ) && moving ) || (( conditions & CLOAK_STANDING ) && !moving ) ||
		(( conditions & CLOAK_ATTACKING ) && attacking ) || (( conditions & CLOAK_RELOADING ) && activity == ACT_RELOAD ) ||
		(( conditions & CLOAK_NOT_ON_GROUND ) && !onGround ) || (( conditions & CLOAK_ON_GROUND ) && onGround ) ||
		(( conditions & CLOAK_NO_ENEMY ) && !hasEnemy ) || (( conditions & CLOAK_ENEMY ) && hasEnemy ) ||
		(( conditions & CLOAK_TAKING_DAMAGE ) && ( self->HasConditions( bits_COND_LIGHT_DAMAGE | bits_COND_HEAVY_DAMAGE ) ||
			( self->m_flLastHurt > 0.0f && gpGlobals->time - self->m_flLastHurt < 0.2f ))) ||
		(( conditions & CLOAK_HOPPING ) && !swims && !onGround && pev->velocity != g_vecZero );
}

void EntityTemplates_Cloak( CBaseMonster *self )
{
	// a glow shell owns the look as long as it lasts
	if( self->m_flCloakAlpha < 0.0f || self->m_flGlowShellEnd != 0.0f )
		return;
	const entity_template_t *source = TemplateOf( self );
	if( !source || !source->cloak )
		return;

	const template_cloak_t &cloak = *source->cloak;
	entvars_t *pev = self->pev;
	const bool dead = pev->deadflag != DEAD_NO;
	const bool met = !dead && CloakCondition( self, cloak.conditions );
	const bool cloaked = !dead && (( cloak.conditions & CLOAK_UNCLOAK ) ? !met : met );
	const float current = pev->rendermode == kRenderNormal ? 255.0f : pev->renderamt;
	const float target = cloaked ? self->m_flCloakAlpha : self->m_flUncloakedAlpha;
	const bool first = !self->m_fCloakStarted;
	self->m_fCloakStarted = true;
	if( current == target )
		return;

	if( cloaked && !first && current == self->m_flUncloakedAlpha )
		self->EmitSoundScript( cloakSoundScript.name );
	// a dead body shows itself at once, it may not think much longer
	const float speed = dead ? 255.0f : cloaked ? cloak.speed : cloak.uncloakSpeed.value_or( cloak.speed );
	pev->renderamt = target > current ? Q_min( current + speed, target ) : Q_max( current - speed, target );
	if( pev->renderamt >= 255.0f && pev->rendermode == kRenderTransTexture )
		pev->rendermode = kRenderNormal;
	else if( pev->renderamt < 255.0f && pev->rendermode == kRenderNormal )
		pev->rendermode = kRenderTransTexture;
}

void EntityTemplates_RechargeShield( CBaseMonster *self )
{
	entvars_t *pev = self->pev;
	if( pev->armortype <= 0.0f || pev->armorvalue >= pev->armortype || self->m_flShieldReserve <= 0.0f ||
		self->m_flNextShieldCharge > gpGlobals->time || !self->IsAlive( ))
		return;
	const entity_template_t *source = TemplateOf( self );
	if( !source || !source->shield )
		return;

	const template_shield_t &shield = *source->shield;
	if( self->m_flShieldHurt > 0.0f && gpGlobals->time < self->m_flShieldHurt + shield.delayAfterHurt )
		return;
	self->m_flNextShieldCharge = gpGlobals->time + Q_max( shield.interval, 0.1f );
	const float charge = Q_min( Q_min( shield.perUpdate, self->m_flShieldReserve ), pev->armortype - pev->armorvalue );
	pev->armorvalue += charge;
	self->m_flShieldReserve -= charge;
}

bool EntityTemplates_PainSound( CBaseMonster *self, float damage )
{
	const entity_template_t *source = TemplateOf( self );
	if( !source || !source->pain )
		return true;

	// some monsters call twice for one hit: one decision for each frame
	if( self->m_flTemplatePainRoll == gpGlobals->time )
		return false;
	self->m_flTemplatePainRoll = gpGlobals->time;

	const template_pain_t &pain = *source->pain;
	if( damage <= pain.lowerBound || ( !pain.whenDying && self->pev->deadflag != DEAD_NO ))
		return false;
	if( self->m_flNextTemplatePain > gpGlobals->time || RANDOM_FLOAT( 0.0f, 1.0f ) > pain.chance )
		return false;
	self->m_flNextTemplatePain = gpGlobals->time + RANDOM_FLOAT( pain.delay[0], pain.delay[1] );
	return true;
}

static float ResourceAmount( CBaseMonster *self, int type )
{
	return type == template_regeneration_t::RESOURCE_STANDARD ? Q_max( self->m_flRegenResource, 0.0f ) :
		type == template_regeneration_t::RESOURCE_NATIVE ? self->NativeResource() : 0.0f;
}

static void SpendResources( CBaseMonster *self, const template_regeneration_t &regeneration, float amount )
{
	for( int type : regeneration.resources )
	{
		const float part = Q_min( amount, ResourceAmount( self, type ));
		if( part <= 0.0f )
			continue;
		if( type == template_regeneration_t::RESOURCE_STANDARD )
			self->m_flRegenResource -= part;
		else self->SpendNativeResource( part );
		amount -= part;
	}
}

// what is left to heal up to the limit, 0 also without the resource that healing needs
static float Healable( CBaseMonster *self, const template_regeneration_t &regeneration )
{
	if( regeneration.health <= 0.0f || !self->IsAlive( ))
		return 0.0f;
	const float left = Q_max( self->pev->max_health * regeneration.limit - self->pev->health, 0.0f );
	if( regeneration.resources[0] == template_regeneration_t::RESOURCE_NONE )
		return left;
	return Q_min( left, ResourceAmount( self, regeneration.resources[0] ) + ResourceAmount( self, regeneration.resources[1] ));
}

// one step: health, the resource it takes, and the effects
static void RegenerationStep( CBaseMonster *self, const template_regeneration_t &regeneration, const regen_look_t &look )
{
	entvars_t *pev = self->pev;
	const float health = Q_min( regeneration.health, Healable( self, regeneration ));
	pev->health += health;
	SpendResources( self, regeneration, health );

	const float height = pev->absmax.z - pev->absmin.z;
	const float side = ( pev->absmax.x - pev->absmin.x ) * 0.3f;
	auto place = [&]()
	{
		return Vector( pev->origin.x + RANDOM_FLOAT( -side, side ), pev->origin.y + RANDOM_FLOAT( -side, side ),
			pev->absmin.z + height * RANDOM_FLOAT( 0.2f, 0.8f ));
	};
	if( regeneration.sprite )
		SendVisualSprite( self->Center(), self->GetVisual( look.sprite ));
	for( int i = 0; i < regeneration.particles; i++ )
		SendVisualRisingSprite( place(), self->GetVisual( look.particle ), Vector( 0.0f, 0.0f, 40.0f ), regeneration.particlesFade );
	for( int i = 0; i < regeneration.beams; i++ )
	{
		const visual_t *visual = self->GetVisual( look.beam );
		CBeam *beam = CreateBeamFromVisual( visual );
		if( !beam )
			break;
		const Vector start = place();
		beam->PointsInit( start, start + Vector( 0.0f, 0.0f, height * 0.6f ));
		beam->pev->spawnflags |= SF_BEAM_TEMPORARY;
		beam->SetThink( &CBaseEntity::SUB_Remove );
		beam->pev->nextthink = gpGlobals->time + Visual_Pick( visual->life );
	}
	self->EmitSoundScript( look.sound.name );
}

void EntityTemplates_Regenerate( CBaseMonster *self )
{
	const entity_template_t *source = TemplateOf( self );
	if( !source || !source->regeneration )
		return;

	const template_regeneration_t &regeneration = *source->regeneration;
	// not while the monster regenerates on purpose
	if( self->m_flNextRegeneration > gpGlobals->time || self->InRegeneration() || Healable( self, regeneration ) <= 0.0f ||
		( self->m_flLastHurt > 0.0f && gpGlobals->time < self->m_flLastHurt + regeneration.delayAfterHurt ))
		return;
	self->m_flNextRegeneration = gpGlobals->time + Q_max( regeneration.interval, 0.1f );
	RegenerationStep( self, regeneration, passiveLook );
}

bool EntityTemplates_WantsRegeneration( CBaseMonster *self )
{
	const entity_template_t *source = TemplateOf( self );
	if( !source || !source->activeRegeneration )
		return false;

	const template_regeneration_t &regeneration = *source->activeRegeneration;
	if( self->m_flNextActiveRegen > gpGlobals->time || Healable( self, regeneration ) <= 0.0f )
		return false;
	const float share = self->m_MonsterState == MONSTERSTATE_COMBAT ? regeneration.combatTrigger : regeneration.nonCombatTrigger;
	if( self->pev->health > share * self->pev->max_health )
		return false;
	self->m_flNextActiveRegen = gpGlobals->time + regeneration.cooldown;
	return true;
}

const char *EntityTemplates_RegenerationSequence( CBaseMonster *self )
{
	const entity_template_t *source = TemplateOf( self );
	return source && source->activeRegeneration ? source->activeRegeneration->sequence.c_str() : "";
}

bool EntityTemplates_ActiveRegeneration( CBaseMonster *self )
{
	const entity_template_t *source = TemplateOf( self );
	if( !source || !source->activeRegeneration )
		return false;

	const template_regeneration_t &regeneration = *source->activeRegeneration;
	if( Healable( self, regeneration ) <= 0.0f )
		return !regeneration.earlyFinish;
	if( self->m_flNextRegeneration <= gpGlobals->time )
	{
		self->m_flNextRegeneration = gpGlobals->time + Q_max( regeneration.interval, 0.1f );
		RegenerationStep( self, regeneration, activeLook );
	}
	return true;
}

bool EntityTemplates_ReplacesTraceAttack( CBaseEntity *self )
{
	const entity_template_t *source = TemplateOf( self );
	return source && !source->traceAttack.empty();
}

bool EntityTemplates_TraceAttack( CBaseEntity *self, entvars_t *pevAttacker, float &damage, const Vector &direction, TraceResult *ptr, int &bitsDamageType, bool &noBlood )
{
	const entity_template_t *source = TemplateOf( self );
	return !source || ApplyTraceRules( source->traceAttack, self, pevAttacker, damage, direction, ptr, bitsDamageType, noBlood );
}

bool EntityTemplates_TakeDamage( CBaseEntity *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float &damage, int &bitsDamageType )
{
	const entity_template_t *source = TemplateOf( self );
	return !source || ApplyDamageRules( source->takeDamage, self, pevInflictor, pevAttacker, damage, bitsDamageType );
}

// the keys of a child, set like those of a map before Spawn
static void ApplyChild( CBaseEntity *child, const template_child_t *variant )
{
	if( !variant )
		return;
	for( const auto &[name, text] : variant->keys )
	{
		// the readers take pointers that are not const
		char key[256], value[1024];
		Q_strncpy( key, name.c_str(), sizeof( key ));
		Q_strncpy( value, text.c_str(), sizeof( value ));

		KeyValueData data;
		data.szClassName = const_cast<char *>( child->GetClassname( ));
		data.szKeyName = key;
		data.szValue = value;
		data.fHandled = FALSE;
		DispatchKeyValue( child->edict(), &data );
		if( !data.fHandled )
			ALERT( at_aiconsole, "%s has no key \"%s\"\n", child->GetClassname(), key );
	}
}

static CBaseEntity *CreateChild( CBaseEntity *owner, const char *defaultClass, const template_child_t *variant )
{
	const char *classname = variant && !variant->classname.empty() ? variant->classname.c_str() : defaultClass;
	CBaseEntity *child = CreateEntityByName( classname );
	if( !child )
	{
		ALERT( at_error, "%s \"%s\": there is no entity \"%s\"\n", owner->GetClassname(), owner->GetTargetname(), classname );
		return nullptr;
	}
	EntityTemplates_Inherit( child, owner );
	ApplyChild( child, variant );
	return child;
}

CBaseEntity *EntityTemplates_CreateChild( CBaseEntity *owner, const char *defaultClass )
{
	const entity_template_t *source = TemplateOf( owner );
	const template_child_t *variant = nullptr;
	if( source && !source->children.empty( ))
	{
		float sum = 0.0f;
		for( const template_child_t &child : source->children )
			sum += child.chance;
		float left = RANDOM_FLOAT( 0.0f, sum );
		for( const template_child_t &child : source->children )
		{
			variant = &child;
			if(( left -= child.chance ) <= 0.0f && child.chance > 0.0f )
				break;
		}
	}
	return CreateChild( owner, defaultClass, variant );
}

CBaseEntity *EntityTemplates_SpawnChild( CBaseEntity *owner, const char *defaultClass, const Vector &origin, const Vector &angles, edict_t *pentOwner )
{
	CBaseEntity *child = EntityTemplates_CreateChild( owner, defaultClass );
	if( !child )
		return nullptr;
	child->SetAbsOrigin( origin );
	child->SetAbsAngles( angles );
	child->pev->owner = pentOwner;
	if( DispatchSpawn( child->edict( )) < 0 )
	{
		UTIL_Remove( child );
		return nullptr;
	}
	return child;
}

static void PrecacheVariant( CBaseEntity *owner, const char *defaultClass, const template_child_t *variant )
{
	// the templates of what is created may name further entities, also this one again
	static int depth;
	if( depth > 2 )
		return;
	CBaseEntity *child = CreateChild( owner, defaultClass, variant );
	if( !child )
		return;
	depth++;
	if( !FStringNull( child->pev->model ))
		PRECACHE_MODEL( STRING( child->pev->model ));
	{
		CTemplateScope scope( child );
		EntityTemplates_Precache( child );
		child->Precache();
	}
	depth--;
	REMOVE_ENTITY( child->edict( ));
}

void EntityTemplates_PrecacheChildren( CBaseEntity *owner, const char *defaultClass )
{
	const entity_template_t *source = TemplateOf( owner );
	if( !source || source->children.empty( ))
		PrecacheVariant( owner, defaultClass, nullptr );
	else for( const template_child_t &variant : source->children )
		PrecacheVariant( owner, defaultClass, &variant );
}

// an item that falls out of a monster
static void DropTemplateItem( CBaseEntity *owner, const template_child_t &variant, const Vector &origin, const Vector &velocity )
{
	CBaseEntity *item = CreateChild( owner, "", &variant );
	if( !item )
		return;
	item->SetAbsOrigin( origin );
	item->SetAbsAngles( owner->GetAbsAngles( ));
	item->pev->owner = owner->edict();
	if( DispatchSpawn( item->edict( )) < 0 )
	{
		UTIL_Remove( item );
		return;
	}
	item->SetLocalVelocity( velocity );
	item->SetLocalAvelocity( Vector( 0.0f, RANDOM_FLOAT( 0.0f, 100.0f ), 0.0f ));
	item->pev->spawnflags |= SF_NORESPAWN;
}

bool EntityTemplates_DropEquipment( CBaseMonster *self, const Vector *gunPosition )
{
	const entity_template_t *source = TemplateOf( self );
	if( !source || !source->equipment )
		return false;
	if( self->m_fEquipmentDropped )
		return true;
	self->m_fEquipmentDropped = true;

	// the bits of the key "weapons": bit 0 is the weapon number 1
	int weapons = 0;
	for( int i = 0; i < 32; i++ )
	{
		if( self->HasWeapon( i + 1 ))
			weapons |= BIT( i );
	}
	for( const template_equipment_t &entry : *source->equipment )
	{
		if( entry.weapons )
		{
			const int wanted = *entry.weapons;
			using Match = template_equipment_t::Match;
			const bool fits = entry.match == Match::One ? ( weapons & wanted ) != 0 :
				entry.match == Match::All ? ( weapons & wanted ) == wanted :
				entry.match == Match::None ? ( weapons & wanted ) == 0 : weapons == wanted;
			if( !fits )
				continue;
		}
		Vector origin = entry.atBody || !gunPosition ? self->Center() : *gunPosition;
		// the gun of a monster at a wall can be inside of the wall
		TraceResult tr;
		UTIL_TraceLine( self->Center(), origin, ignore_monsters, self->edict(), &tr );
		if( !tr.fStartSolid && tr.flFraction != 1.0f )
			origin = self->Center();
		DropTemplateItem( self, entry.item, origin, self->GetAbsVelocity( ));
	}
	return true;
}

void EntityTemplates_DropLoot( CBaseMonster *self, bool gibbed )
{
	const entity_template_t *source = TemplateOf( self );
	if( !source || !source->loot )
		return;

	const float speed = gibbed ? 100.0f : 75.0f;
	auto drop = [&]( const template_child_t &item )
	{
		DropTemplateItem( self, item, self->Center(), Vector( RANDOM_FLOAT( -speed, speed ),
			RANDOM_FLOAT( -speed, speed ), RANDOM_FLOAT( speed * 2.0f, speed * 3.0f )));
	};
	auto lucky = []( const template_child_t &item )
	{
		return item.chance >= 1.0f || ( item.chance > 0.0f && RANDOM_FLOAT( 0.0f, 1.0f ) <= item.chance );
	};

	const template_loot_t &loot = *source->loot;
	if( loot.maxWeight <= 0.0f )
	{
		for( const auto &[item, weight] : loot.items )
		{
			if( lucky( item ))
				drop( item );
		}
		return;
	}

	// in random order until the weight is used up, the first one may be heavier
	std::vector<size_t> order( loot.items.size( ));
	for( size_t i = 0; i < order.size(); i++ )
		order[i] = i;
	for( size_t i = order.size(); i > 1; i-- )
		std::swap( order[i - 1], order[RANDOM_LONG( 0, i - 1 )] );
	float total = 0.0f;
	for( size_t index : order )
	{
		const auto &[item, weight] = loot.items[index];
		if(( total > 0.0f && total + weight > loot.maxWeight ) || !lucky( item ))
			continue;
		drop( item );
		if(( total += weight ) >= loot.maxWeight )
			break;
	}
}

float CBaseEntity::GetSkillValue( const char *name ) const
{
	return EntityTemplates_Skill( this, name );
}

int EntityTemplates_SoundMask( const CBaseEntity *entity, int usual )
{
	const entity_template_t *source = TemplateOf( entity );
	if( !source )
		return usual;
	switch( source->hearing )
	{
	case entity_template_t::Hearing::Replace:	return source->soundMask;
	case entity_template_t::Hearing::Add:		return usual | source->soundMask;
	case entity_template_t::Hearing::Remove:	return usual & ~source->soundMask;
	default:					return usual;
	}
}

bool EntityTemplates_SquadMayJoin( const CBaseEntity *leader, const CBaseEntity *recruit, bool sameClass )
{
	const entity_template_t *own = TemplateOf( leader );
	const entity_template_t *other = TemplateOf( recruit );
	if( other && other->squadDeny.value_or( false ))
		return false;
	if( !sameClass && !( own && own->squadOtherClass.value_or( false )))
		return false;
	const bool needClassname = ( own && own->squadSameClass.value_or( false )) || ( other && other->squadSameClass.value_or( false ));
	if( needClassname && !FStrEq( STRING( leader->pev->classname ), STRING( recruit->pev->classname )))
		return false;
	const bool needTemplate = ( own && own->squadSameTemplate.value_or( false )) || ( other && other->squadSameTemplate.value_or( false ));
	return !needTemplate || own == other;
}

void EntityTemplates_CollisionBox( CBaseEntity *entity )
{
	const entity_template_t *source = TemplateOf( entity );
	if( !source || !source->collisionBox )
		return;
	entity->pev->absmin = entity->GetAbsOrigin() + source->collisionBox->mins;
	entity->pev->absmax = entity->GetAbsOrigin() + source->collisionBox->maxs;
}

int EntityTemplates_GrappleSize( const CBaseEntity *entity )
{
	const entity_template_t *source = TemplateOf( entity );
	return source && source->grappleSize ? *source->grappleSize : -1;
}

int EntityTemplates_HitgroupBlood( const CBaseEntity *entity, int hitgroup, int usual )
{
	if( const entity_template_t *source = TemplateOf( entity ))
	{
		for( const auto &entry : source->hitgroupBlood )
		{
			if( entry.first == hitgroup )
				return entry.second;
		}
	}
	return usual;
}

const std::vector<template_gib_t> *EntityTemplates_GibDisposition( const CBaseEntity *entity )
{
	const entity_template_t *source = TemplateOf( entity );
	const CBaseMonster *monster = const_cast<CBaseEntity *>( entity )->MyMonsterPointer();
	// a model of the map has its own pieces
	if( !source || source->gibs.empty() || ( monster && !FStringNull( monster->m_iszGibModel )))
		return nullptr;
	return &source->gibs;
}

const char *EntityTemplates_GibPieceModel( const template_gib_t &gib )
{
	const visual_t *visual = g_visuals.Find( gib.visual );
	return visual && !visual->model.empty() ? visual->model.c_str() : nullptr;
}

static const template_melee_t *MeleeOf( CBaseMonster *monster, int event )
{
	const entity_template_t *source = event ? TemplateOf( monster ) : nullptr;
	if( !source )
		return nullptr;
	const auto it = source->melee.find( event );
	return it != source->melee.end() ? &it->second : nullptr;
}

void EntityTemplates_MeleeTrace( CBaseMonster *monster, float &distance, float &height, int &damage, int &types )
{
	const template_melee_t *melee = MeleeOf( monster, monster->m_iAttackEvent );
	if( !melee )
		return;
	if( melee->distance )
		distance = *melee->distance;
	if( melee->height )
		height = melee->heightIsFactor ? monster->pev->size.z * *melee->height : *melee->height;
	if( damage <= 0 )
		return;	// only a test whether something is there
	if( melee->damage )
		damage = static_cast<int>( PickValue( *melee->damage, damage ));
	if( melee->types )
		types = melee->replaceTypes ? melee->types : types | melee->types;
}

void EntityTemplates_MeleeAftermath( CBaseMonster *monster, int event, CBaseEntity *hurt, const Vector &oldPunch, const Vector &oldVelocity )
{
	const template_melee_t *melee = MeleeOf( monster, event );
	if( !melee || !FBitSet( hurt->pev->flags, FL_MONSTER | FL_CLIENT ))
		return;
	if( melee->punch )
		hurt->pev->punchangle = oldPunch + *melee->punch;
	if( melee->knock && ( !melee->knockPlayerOnly || hurt->IsPlayer( )))
	{
		UTIL_MakeVectors( monster->GetAbsAngles( ));
		hurt->SetAbsVelocity( oldVelocity + gpGlobals->v_forward * melee->knock->x + gpGlobals->v_right * melee->knock->y +
			gpGlobals->v_up * melee->knock->z );
	}
}

int EntityTemplates_CheckMelee( const CBaseEntity *monster, int attack, float dot, float distance )
{
	const entity_template_t *source = TemplateOf( monster );
	if( !source || ( !source->checkDistance[attack] && !source->checkDot[attack] ))
		return -1;
	return distance <= source->checkDistance[attack].value_or( 64.0f ) && dot >= source->checkDot[attack].value_or( 0.7f );
}

float EntityTemplates_LeapSpeed( const CBaseEntity *monster, float usual )
{
	const entity_template_t *source = TemplateOf( monster );
	return source && source->leapSpeed ? *source->leapSpeed : usual;
}

float EntityTemplates_LeapHeight( const CBaseEntity *monster, float usual )
{
	const entity_template_t *source = TemplateOf( monster );
	return source && source->leapHeight ? *source->leapHeight : usual;
}

float EntityTemplates_LeapDamage( const CBaseEntity *monster, float usual )
{
	const entity_template_t *source = TemplateOf( monster );
	return source && source->leapDamage ? PickValue( *source->leapDamage, usual ) : usual;
}

void EntityTemplates_LeapPunch( const CBaseEntity *monster, CBaseEntity *hurt )
{
	const entity_template_t *source = TemplateOf( monster );
	if( source && source->leapPunch && hurt->IsPlayer( ))
		hurt->pev->punchangle = *source->leapPunch;
}
