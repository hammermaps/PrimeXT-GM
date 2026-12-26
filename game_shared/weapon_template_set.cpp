/*
weapon_template_set.cpp - weapons described by JSON: templates/weapons.json and templates/weapons/<name>.json
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <iterator>
#include <set>
#include "weapon_template_set.h"

using rapidjson::Value;

namespace
{
	const float BIG = 100000.0f;

	// Values of the engine headers, which this file does without
	enum { AUTO_CHANNEL = 0, WEAPON_CHANNEL = 1, ITEM_CHANNEL = 3, STATIC_CHANNEL = 6 };
	enum { SHELL_NONE = 0, SHELL_BRASS = 1, SHELL_SHOTGUN = 2 };
	enum { VOLUME_LOUD = 1000, VOLUME_NORMAL = 600, VOLUME_QUIET = 200 };
	enum { FLASH_BRIGHT = 512, FLASH_NORMAL = 256, FLASH_DIM = 128 };

	struct name_t { const char *name; int value; };

	template <size_t N>
	bool FindName( const name_t ( &names )[N], std::string_view text, int &result )
	{
		for( const name_t &entry : names )
		{
			if( text == entry.name )
			{
				result = entry.value;
				return true;
			}
		}
		return false;
	}

	struct context_t
	{
		std::string			file;
		config::ErrorList	&errors;
		std::set<std::string> &reported;	// parts are read several times
		std::set<std::string> &ignored;

		void Error( const std::string &message )
		{
			if( reported.insert( file + message ).second )
				errors.Add( file, 0, message );
		}
	};

	// part of the format, but without effect here
	const std::set<std::string_view> IGNORED = { "gunsmoke", "dropammo", "dropammo_secondary", "tool", "viewmodel_beams", "laser_spot_on_charge", "player_maxspeed",
		"player_maxspeed_alt", "player_maxspeed_on_charge", "iron_sight", "print_message", "prefer_resuming_fire_anim", "prioritize_primary_attack", "shared_charge_and_cooldown",
		"switch_mode_delay_empty", "bounce_sound_type", "suspend_laser", "flags", "alpha", "rendermode", "framerate", "renderfx" };

	// An object of the file. Wrong types and keys that nobody has asked for are reported.
	class Object
	{
	public:
		Object( const Value &value, std::string path, context_t &context ) : m_value( value ), m_path( std::move( path )), m_context( context ) {}
		Object( const Object & ) = delete;

		~Object()
		{
			for( auto member = m_value.MemberBegin(); member != m_value.MemberEnd(); ++member )
			{
				if( m_known.count( member->name.GetString( )))
					continue;
				if( IGNORED.count( member->name.GetString( )))
					m_context.ignored.insert( Path( member->name.GetString( )));
				else
					Error( member->name.GetString(), "is not supported" );
			}
		}

		const Value *Find( const char *key )
		{
			m_known.insert( key );
			const auto member = m_value.FindMember( key );
			return member != m_value.MemberEnd() ? &member->value : nullptr;
		}

		bool IsNull( const char *key )
		{
			const Value *value = Find( key );
			return value && value->IsNull();
		}

		void Error( const char *key, const char *message )
		{
			m_context.Error( "\"" + Path( key ) + "\" " + message );
		}

		// somebody else reads this object
		void IgnoreRest()
		{
			for( auto member = m_value.MemberBegin(); member != m_value.MemberEnd(); ++member )
				m_known.insert( member->name.GetString( ));
		}

		std::string Path( const char *key ) const { return m_path.empty() || m_path.back() == '.' ? m_path + key : m_path + "." + key; }
		context_t &Context() { return m_context; }

		bool Read( const char *key, float &result )
		{
			const Value *value = Find( key );
			if( !value )
				return false;
			if( !value->IsNumber() || std::fabs( value->GetFloat( )) > BIG )
				return Error( key, "must be a number" ), false;
			result = value->GetFloat();
			return true;
		}

		bool Read( const char *key, int &result )
		{
			const Value *value = Find( key );
			if( !value )
				return false;
			if( !value->IsInt() || std::abs( value->GetInt( )) > (int)BIG )
				return Error( key, "must be an integer" ), false;
			result = value->GetInt();
			return true;
		}

		bool Read( const char *key, bool &result )
		{
			const Value *value = Find( key );
			if( !value )
				return false;
			if( !value->IsBool( ))
				return Error( key, "must be true or false" ), false;
			result = value->GetBool();
			return true;
		}

		// null empties it
		bool Read( const char *key, std::string &result )
		{
			const Value *value = Find( key );
			if( !value )
				return false;
			if( !value->IsString() && !value->IsNull( ))
				return Error( key, "must be a string" ), false;
			result = value->IsString() ? value->GetString() : "";
			return true;
		}

		bool Read( const char *key, weapon_range_t &result )
		{
			const Value *value = Find( key );
			if( !value )
				return false;
			if( !IsRange( *value ) || !config::ParseRange( *value, -BIG, BIG, result.min, result.max ))
				return Error( key, "must be a number or a range" ), false;
			return true;
		}

		bool Read( const char *key, weapon_anims_t &result )
		{
			const Value *value = Find( key );
			if( !value )
				return false;
			weapon_anims_t anims;
			if( value->IsInt( ))
				anims.push_back( value->GetInt( ));
			else if( value->IsArray( ))
			{
				for( const Value &item : value->GetArray( ))
				{
					if( !item.IsInt( ))
						return Error( key, "must be a list of animation numbers" ), false;
					anims.push_back( item.GetInt( ));
				}
			}
			else if( !value->IsNull( ))
				return Error( key, "must be a list of animation numbers" ), false;
			result = std::move( anims );
			return true;
		}

		template <size_t N>
		bool Read( const char *key, const name_t ( &names )[N], int &result )
		{
			const Value *value = Find( key );
			if( !value )
				return false;
			if( value->IsInt( ))
				return Read( key, result );
			if( !value->IsString() || !FindName( names, value->GetString(), result ))
				return Error( key, "has an unknown value" ), false;
			return true;
		}

		bool Read( const char *key, std::vector<std::string> &result )
		{
			const Value *value = Find( key );
			if( !value )
				return false;
			std::vector<std::string> strings;
			if( value->IsString( ))
				strings.push_back( value->GetString( ));
			else if( value->IsArray( ))
			{
				for( const Value &item : value->GetArray( ))
				{
					if( !item.IsString( ))
						return Error( key, "must be a list of strings" ), false;
					strings.push_back( item.GetString( ));
				}
			}
			else
				return Error( key, "must be a list of strings" ), false;
			result = std::move( strings );
			return true;
		}

		static bool IsRange( const Value &value )
		{
			if( value.IsArray( ))
				return value.Size() == 2 && value[0].IsNumber() && value[1].IsNumber();
			if( value.IsObject( ))
				return value.MemberCount() == 2 && value.HasMember( "min" ) && value.HasMember( "max" ) && value["min"].IsNumber() && value["max"].IsNumber();
			return value.IsNumber() || value.IsString();
		}

		// the part with this name, if it is an object
		template <class Function>
		void With( const char *key, const Function &function )
		{
			const Value *value = Find( key );
			if( !value )
				return;
			if( !value->IsObject( ))
				return Error( key, "must be an object" );
			Object part( *value, Path( key ), m_context );
			function( part );
		}

	private:
		const Value &m_value;
		std::string m_path;
		context_t &m_context;
		std::set<std::string, std::less<>> m_known;
	};

	const name_t CHANNELS[] = { { "auto", 0 }, { "weapon", 1 }, { "voice", 2 }, { "item", 3 }, { "body", 4 }, { "stream", 5 }, { "static", 6 } };
	const name_t ATTENUATIONS[] = { { "none", 0 }, { "norm", 80 }, { "static", 125 }, { "idle", 200 } };	// hundredths
	const name_t FIRE_TYPES[] = { { "bullet", weapon_fire_t::BULLETS }, { "bullets", weapon_fire_t::BULLETS }, { "melee", weapon_fire_t::MELEE }, { "projectile", weapon_fire_t::PROJECTILE } };
	const name_t VOLUMES[] = { { "loud", VOLUME_LOUD }, { "normal", VOLUME_NORMAL }, { "quiet", VOLUME_QUIET } };
	const name_t FLASHES[] = { { "bright", FLASH_BRIGHT }, { "normal", FLASH_NORMAL }, { "dim", FLASH_DIM } };
	const name_t SHELL_SOUNDS[] = { { "null", SHELL_NONE }, { "", SHELL_NONE }, { "shell", SHELL_BRASS }, { "shotgun_shell", SHELL_SHOTGUN } };
	const name_t SECONDARIES[] = { { "disabled", weapon_template_t::SECONDARY_DISABLED }, { "alt_fire", weapon_template_t::SECONDARY_FIRE }, { "switch_mode", weapon_template_t::SECONDARY_MODE } };
	const name_t SPREADS[] = { { "qubic", weapon_spread_t::QUBIC }, { "cubic", weapon_spread_t::QUBIC }, { "quadratic", weapon_spread_t::QUADRATIC }, { "recovering", weapon_spread_t::RECOVERING } };
	const name_t GRENADES[] = { { "auto", weapon_fire_t::GRENADE_ANNIVERSARY }, { "classic", weapon_fire_t::GRENADE_CLASSIC }, { "anniversary", weapon_fire_t::GRENADE_ANNIVERSARY } };
	const name_t AI_SOUNDS[] = { { "combat", 1 }, { "world", 2 }, { "player", 4 }, { "carcass", 8 }, { "meat", 16 }, { "danger", 32 }, { "garbage", 64 } };
	const name_t DAMAGE_TYPES[] = { { "generic", 0 }, { "crush", 1<<0 }, { "bullet", 1<<1 }, { "slash", 1<<2 }, { "burn", 1<<3 }, { "freeze", 1<<4 }, { "fall", 1<<5 },
		{ "blast", 1<<6 }, { "club", 1<<7 }, { "shock", 1<<8 }, { "sonic", 1<<9 }, { "energybeam", 1<<10 }, { "drown", 1<<14 }, { "paralyze", 1<<15 }, { "nervegas", 1<<16 },
		{ "poison", 1<<17 }, { "radiation", 1<<18 }, { "acid", 1<<20 }, { "slowburn", 1<<21 }, { "slowfreeze", 1<<22 } };

	void ReadSound( Object &parent, const char *key, weapon_sound_t &sound )
	{
		const Value *value = parent.Find( key );
		if( !value )
			return;
		if( value->IsString() || value->IsArray( ))
		{
			parent.Read( key, sound.waves );
			return;
		}
		parent.With( key, [&]( Object &object )
		{
			object.Read( "waves", sound.waves );
			object.Read( "volume", sound.volume );
			object.Read( "pitch", sound.pitch );
			object.Read( "looped", sound.looped );
			object.Read( "channel", CHANNELS, sound.channel );
			const Value *attenuation = object.Find( "attenuation" );
			int hundredths = 0;
			if( attenuation && attenuation->IsString( ))
			{
				if( object.Read( "attenuation", ATTENUATIONS, hundredths ))
					sound.attenuation = hundredths / 100.0f;
			}
			else
				object.Read( "attenuation", sound.attenuation );
		});
	}

	void ReadDamage( Object &parent, const char *key, weapon_damage_t &damage )
	{
		const Value *value = parent.Find( key );
		if( !value )
			return;

		float number;
		if( value->IsString() && !config::ParseRange( *value, 0.0f, BIG, number, number ))
		{
			damage.skill = value->GetString();
			return;
		}
		if( value->IsObject() && !Object::IsRange( *value ))
		{
			parent.With( key, [&]( Object &object )
			{
				ReadDamage( object, "damage", damage );
				if( object.Find( "type" ))
				{
					std::vector<std::string> names;
					if( !object.Read( "type", names ))
						return;
					damage.type = 0;
					for( const std::string &name : names )
					{
						int bit = 0;
						if( FindName( DAMAGE_TYPES, name, bit ))
							damage.type |= bit;
						else
							object.Error( "type", "has an unknown value" );
					}
				}
			});
			return;
		}
		if( parent.Read( key, damage.value ))
			damage.skill.clear();
	}

	// "4degrees" or the tangent of half the angle
	bool ReadSpreadValue( Object &object, const char *key, float &result )
	{
		static const float DEGREES[] = { 0.0f, 0.00873f, 0.01745f, 0.02618f, 0.03490f, 0.04362f, 0.05234f, 0.06105f, 0.06976f, 0.07846f, 0.08716f };
		const Value *value = object.Find( key );
		if( !value || !value->IsString( ))
			return object.Read( key, result );
		const int degrees = std::atoi( value->GetString( ));
		if( !std::strstr( value->GetString(), "degree" ) || degrees < 1 || degrees > 90 )
			return object.Error( key, "must be a number or for example \"4degrees\"" ), false;
		result = degrees < (int)std::size( DEGREES ) ? DEGREES[degrees] : std::sin( degrees * 0.5f * 3.14159265f / 180.0f );
		return true;
	}

	void ReadCondition( Object &parent, weapon_condition_t &condition )
	{
		parent.With( "conditions", [&]( Object &object )
		{
			bool flag;
			if( object.Read( "in_air", flag ))
				condition.inAir = flag;
			if( object.Read( "ducking", flag ))
				condition.ducking = flag;
			const Value *moving = object.Find( "moving" );
			if( moving && moving->IsBool( ))
				condition.moving = moving->GetBool() ? 0.0f : -1.0f;
			else
				object.Read( "moving", condition.moving );
		});
	}

	// calls the function for every object of a list
	template <class Function>
	void ForEachObject( Object &parent, const char *key, const Function &function )
	{
		const Value *value = parent.Find( key );
		if( !value || !value->IsArray( ))
			return;
		int index = 0;
		for( const Value &item : value->GetArray( ))
		{
			const std::string name = std::string( key ) + "[" + std::to_string( index++ ) + "]";
			if( !item.IsObject( ))
			{
				parent.Error( name.c_str(), "must be an object" );
				continue;
			}
			Object object( item, parent.Path( name.c_str( )), parent.Context( ));
			function( object );
		}
	}

	void ReadSpread( Object &parent, weapon_spread_t &result )
	{
		const Value *value = parent.Find( "spread" );
		if( !value )
			return;

		weapon_spread_t spread;
		weapon_spread_rule_t rule;
		const auto readStatic = [&]( Object &object, weapon_spread_rule_t &rule )
		{
			ReadSpreadValue( object, "vertical", rule.y );
			ReadSpreadValue( object, "lateral", rule.x );
		};

		if( value->IsArray( ))
		{
			ForEachObject( parent, "spread", [&]( Object &object )
			{
				weapon_spread_rule_t entry;
				ReadCondition( object, entry.condition );
				const Value *inner = object.Find( "spread" );
				if( inner && inner->IsObject( ))
					object.With( "spread", [&]( Object &sides ) { readStatic( sides, entry ); } );
				else if( ReadSpreadValue( object, "spread", entry.x ))
					entry.y = entry.x;
				spread.rules.push_back( entry );
			});
		}
		else if( !value->IsObject( ))
		{
			if( !ReadSpreadValue( parent, "spread", rule.x ))
				return;
			rule.y = rule.x;
			spread.rules.push_back( rule );
		}
		else if( !value->HasMember( "inaccuracy" ))
		{
			parent.With( "spread", [&]( Object &object ) { readStatic( object, rule ); } );
			spread.rules.push_back( rule );
		}
		else
		{
			parent.With( "spread", [&]( Object &object )
			{
				object.Read( "inaccuracy", spread.inaccuracy );
				spread.max = spread.inaccuracy;
				object.Read( "max_inaccuracy", spread.max );
				object.Read( "inaccuracy_shift", spread.shift );
				object.Read( "factor", spread.factor );
				float divisor = 0.0f;
				if( object.Read( "divisor", divisor ) && divisor != 0.0f )
					spread.factor = 1.0f / divisor;
				int type = object.Read( "recovery_time", spread.recovery ) ? weapon_spread_t::RECOVERING : weapon_spread_t::QUBIC;
				object.Read( "type", SPREADS, type );
				spread.type = static_cast<weapon_spread_t::type_t>( type );

				const auto readRule = [&]( Object &item )
				{
					weapon_spread_rule_t entry;
					ReadCondition( item, entry.condition );
					item.Read( "base", entry.x );
					item.Read( "factor", entry.y );
					spread.rules.push_back( entry );
				};
				const Value *rules = object.Find( "spread" );
				if( rules && rules->IsObject( ))
					object.With( "spread", readRule );
				else
					ForEachObject( object, "spread", readRule );
				if( spread.rules.empty( ))
					spread.rules.push_back( { {}, 0.0f, 0.02f } );
			});
		}
		result = std::move( spread );
	}

	void ReadKick( Object &object, weapon_kick_t &kick )
	{
		object.Read( "vertical", kick.vertical );
		object.Read( "lateral", kick.lateral );
		object.Read( "vertical_max", kick.verticalMax );
		object.Read( "lateral_max", kick.lateralMax );
		object.Read( "vertical_modifier", kick.verticalModifier );
		object.Read( "lateral_modifier", kick.lateralModifier );
		int unused = 0;
		object.Read( "vertical_persistance", unused );	// has no effect in the reference either
		object.Read( "lateral_persistance", kick.lateralPersistence );
	}

	void ReadKickPart( Object &parent, const char *key, weapon_kick_t &kick )
	{
		const Value *value = parent.Find( key );
		if( value && value->IsObject( ))
			parent.With( key, [&]( Object &object ) { ReadKick( object, kick ); } );
		else if( parent.Read( key, kick.vertical ))
			kick.lateral = kick.vertical;
	}

	void ReadKicks( Object &parent, std::vector<weapon_kick_t> &result )
	{
		const Value *value = parent.Find( "kickback" );
		if( !value )
			return;
		result.clear();
		if( value->IsArray( ))
		{
			ForEachObject( parent, "kickback", [&]( Object &object )
			{
				weapon_kick_t kick;
				ReadCondition( object, kick.condition );
				ReadKickPart( object, "kickback", kick );
				result.push_back( kick );
			});
			return;
		}
		weapon_kick_t kick;
		ReadKickPart( parent, "kickback", kick );
		result.push_back( kick );
	}

	bool ReadOffset( Object &parent, const char *key, weapon_offset_t &offset, int *attachment = nullptr )
	{
		bool any = false;
		parent.With( key, [&]( Object &object )
		{
			const bool attached = attachment && object.Read( "attachment", *attachment );
			any |= object.Read( "up", offset.up );
			any |= object.Read( "side", offset.side );
			any |= object.Read( "forward", offset.forward );
			if( attachment && any && !attached )
				*attachment = 0;
		});
		return any;
	}

	void ReadShake( Object &parent, const char *key, weapon_shake_t &shake )
	{
		parent.With( key, [&]( Object &object )
		{
			object.Read( "amplitude", shake.amplitude );
			object.Read( "frequency", shake.frequency );
			object.Read( "duration", shake.duration );
		});
	}

	void ReadFirePhases( Object &object, std::vector<weapon_offset_t> &result )
	{
		const Value *value = object.Find( "fire_phase_offsets" );
		if( !value )
			return;
		result.clear();
		if( value->IsArray( ))
		{
			ForEachObject( object, "fire_phase_offsets", [&]( Object &item )
			{
				weapon_offset_t phase;
				item.Read( "side", phase.side );
				item.Read( "up", phase.up );
				result.push_back( phase );
			});
			return;
		}
		object.With( "fire_phase_offsets", [&]( Object &item )
		{
			static const name_t SHAPES[] = { { "circle", 0 }, { "square", 1 } };
			static const name_t ORIENTATIONS[] = { { "clockwise", -1 }, { "counter-clockwise", 1 } };
			float angle = 0.0f, distance = 8.0f;
			int count = 2, square = 0, orientation = -1;
			item.Read( "start_angle", angle );
			item.Read( "distance", distance );
			item.Read( "count", count );
			item.Read( "type", SHAPES, square );
			item.Read( "orientation", ORIENTATIONS, orientation );
			count = std::clamp( count, 1, 64 );
			for( int i = 0; i < count; i++, angle += 360.0f / count * orientation )
			{
				const float radians = angle * 3.14159265f / 180.0f;
				const float x = std::cos( radians ), y = std::sin( radians );
				const float scale = square ? distance / std::max( std::fabs( x ), std::fabs( y )) : distance;
				result.push_back( { y * scale, x * scale, 0.0f } );
			}
		});
	}

	void ReadProjectile( Object &object, weapon_fire_t &fire )
	{
		const Value *name = object.Find( "name" );
		if( name && name->IsString() && fire.projectile != name->GetString( ))
		{
			// another projectile doesn't take over what the first one has set
			fire.projectileSpeed = 0.0f;
			fire.projectileTemplate.clear();
			fire.projectileTemplateText.clear();
			fire.grenadePhysics = weapon_fire_t::GRENADE_NO;
		}
		object.Read( "name", fire.projectile );
		const Value *projectileTemplate = object.Find( "ent_template" );
		if( projectileTemplate && projectileTemplate->IsObject( ))
		{
			// has no name of its own
			fire.projectileTemplate = object.Path( "ent_template" );
			fire.projectileTemplateText = config::WrapJson( fire.projectileTemplate, *projectileTemplate );
		}
		else if( object.Read( "ent_template", fire.projectileTemplate ))
			fire.projectileTemplateText.clear();
		ReadOffset( object, "offset", fire.projectileOffset );
		object.Read( "respect_punchangle", fire.projectilePunch );
		object.Read( "adjust_to_cross", fire.projectileToCross );
		object.Read( "speed", fire.projectileSpeed );
		object.Read( "time", fire.projectileTime );
		object.Read( "time_min", fire.projectileTimeMin );
		object.Read( "cooked", fire.projectileCooked );
		ReadFirePhases( object, fire.firePhases );
		object.Read( "far_throw_anims", fire.farThrowAnims );
		object.Read( "farthest_throw_anims", fire.farthestThrowAnims );

		static const name_t ADDITIONS[] = { { "absolute", weapon_fire_t::ADD_ABSOLUTE }, { "projection", weapon_fire_t::ADD_PROJECTION } };
		int number = fire.projectileAdd;
		const Value *add = object.Find( "add_player_velocity" );
		if( add && add->IsBool( ))
			number = add->GetBool() ? weapon_fire_t::ADD_ABSOLUTE : weapon_fire_t::ADD_NOTHING;
		else
			object.Read( "add_player_velocity", ADDITIONS, number );
		fire.projectileAdd = static_cast<weapon_fire_t::add_velocity_t>( number );

		number = fire.grenadePhysics;
		const Value *grenade = object.Find( "grenade_physics" );
		if( grenade && grenade->IsBool( ))
			number = grenade->GetBool() ? weapon_fire_t::GRENADE_ANNIVERSARY : weapon_fire_t::GRENADE_NO;
		else
			object.Read( "grenade_physics", GRENADES, number );
		fire.grenadePhysics = static_cast<weapon_fire_t::grenade_t>( number );
	}

	void ReadShell( Object &object, weapon_fire_t &fire )
	{
		object.Read( "count", fire.shells );
		fire.shells = std::clamp( fire.shells, 0, 8 );
		ReadOffset( object, "offset", fire.shellOffset, &fire.shellAttachment );
		if( object.IsNull( "sound_type" ))
			fire.shellSound = SHELL_NONE;
		else
			object.Read( "sound_type", SHELL_SOUNDS, fire.shellSound );
		object.Read( "model", fire.shellModel );
		object.Read( "model_alternating", fire.shellModelAlternating );
		object.Read( "left_side", fire.shellLeftSide );
		object.Read( "eject_delay", fire.shellDelay );
		object.With( "velocity", [&]( Object &velocity )
		{
			velocity.Read( "up", fire.shellUp );
			velocity.Read( "side", fire.shellSide );
			velocity.Read( "forward", fire.shellForward );
		});
	}

	void ReadFire( Object &object, weapon_fire_t &fire, bool alternative )
	{
		if( alternative )
		{
			// what the main attack does with an empty clip only counts as long as the usual value is the same
			if( object.Find( "anims" ))
				fire.hasAnimsLast = false;
			if( object.Find( "idle_delay" ))
				fire.hasIdleDelayEmpty = false;
		}

		int number = fire.type;
		if( object.Read( "type", FIRE_TYPES, number ))
			fire.type = static_cast<weapon_fire_t::type_t>( number );

		// neither does another projectile take over the damage of the first attack
		object.With( "projectile", [&]( Object &projectile )
		{
			const Value *name = projectile.Find( "name" );
			if( name && name->IsString() && fire.projectile != name->GetString( ))
				fire.damage = {};
			projectile.IgnoreRest();
		});
		ReadDamage( object, "damage", fire.damage );
		ReadDamage( object, "damage_charged_factor", fire.damageChargedFactor );
		ReadDamage( object, "damage_charged_max", fire.damageChargedMax );
		object.Read( "subsequent_swing_dmg_factor", fire.nextSwingFactor );

		object.Read( "anims", fire.anims );
		if( object.IsNull( "anims_last_shot" ))
			fire.hasAnimsLast = false;
		else if( object.Read( "anims_last_shot", fire.animsLast ))
			fire.hasAnimsLast = true;
		object.Read( "hit_anims", fire.hitAnims );
		object.Read( "charge_anims", fire.chargeAnims );
		object.Read( "cooldown_anims", fire.cooldownAnims );
		object.Read( "charge_time", fire.chargeTime );
		object.Read( "cooldown_time", fire.cooldownTime );
		object.Read( "charge_allow_holster", fire.chargeHolster );
		object.Read( "charge_ammo_check", fire.chargeAmmoCheck );
		object.Read( "charge_underwater_check", fire.chargeUnderwaterCheck );
		bool charged = false;
		if( object.Read( "charged_attack", charged ))
			fire.chargeEachFire = fire.chargeDamage = charged;
		object.Read( "charge_each_fire", fire.chargeEachFire );
		object.Read( "charge_damage", fire.chargeDamage );

		ReadSound( object, "sound", fire.sound );
		ReadSound( object, "sound_additional", fire.soundAdditional );
		ReadSound( object, "hit_body_sound", fire.hitBodySound );
		ReadSound( object, "hit_wall_sound", fire.hitWallSound );
		if( object.Find( "empty_sound" ))
			fire.standardEmptySound = false;
		ReadSound( object, "empty_sound", fire.emptySound );
		object.Read( "use_standard_empty_sound", fire.standardEmptySound );
		ReadSound( object, "charge_sound", fire.chargeSound );
		ReadSound( object, "cooldown_sound", fire.cooldownSound );
		ReadSound( object, "pump_sound", fire.pumpSound );
		object.Read( "pump_delay", fire.pumpDelay );

		ReadSpread( object, fire.spread );
		object.Read( "cycle_time", fire.cycle );
		object.Read( "cycle_time_last_shot", fire.cycleLast );
		object.Read( "hit_cycle_time", fire.hitCycle );
		object.Read( "idle_delay", fire.idleDelay );
		if( object.Read( "idle_delay_empty", fire.idleDelayEmpty ))
			fire.hasIdleDelayEmpty = true;
		object.Read( "ammo_per_fire", fire.ammoPerFire );
		object.Read( "allow_underwater", fire.allowUnderwater );
		object.Read( "bullet_count", fire.bullets );
		fire.bullets = std::clamp( fire.bullets, 1, 64 );
		object.Read( "tracer_freq", fire.tracerFreq );
		object.Read( "burst", fire.burst );
		fire.burst = std::clamp( fire.burst, 0, 32 );
		object.Read( "burst_interval", fire.burstInterval );
		object.Read( "semiauto", fire.semiauto );
		object.Read( "use_secondary_ammo", fire.secondaryAmmo );
		object.Read( "muzzleflash", fire.muzzleflash );
		object.Read( "weapon_volume", VOLUMES, fire.volume );
		object.Read( "weapon_flash", FLASHES, fire.flash );
		object.Read( "delay_after_empty", fire.delayAfterEmpty );
		object.Read( "delay_underwater", fire.delayUnderwater );
		object.Read( "bullet_distance", fire.bulletDistance );
		object.Read( "range_modifier", fire.rangeModifier );
		object.Read( "melee_distance", fire.meleeDistance );
		object.Read( "switch_mode_delay", fire.switchModeDelay );

		const Value *autoaim = object.Find( "autoaim" );
		if( autoaim && autoaim->IsString( ))
			fire.autoaim = std::sin( std::clamp( std::atoi( autoaim->GetString( )), 0, 45 ) * 3.14159265f / 180.0f );
		else
			object.Read( "autoaim", fire.autoaim );

		object.Read( "client_punch_pitch", fire.punchPitch );
		object.Read( "client_punch_yaw", fire.punchYaw );
		ReadKicks( object, fire.kicks );
		object.Read( "kickback_on_hit_only", fire.kickOnHitOnly );
		object.Read( "pushback_force", fire.pushback );
		object.Read( "pushback_vertical", fire.pushbackVertical );
		ReadShake( object, "shake", fire.shake );
		ReadShake( object, "hit_shake", fire.hitShake );
		object.Read( "smack_delay", fire.smackDelay );
		object.Read( "hit_decal", fire.hitDecal );
		object.Read( "prevent_movement", fire.preventMovement );
		object.Read( "laser_suspend_time", fire.laserSuspend );

		object.With( "shell", [&]( Object &shell ) { ReadShell( shell, fire ); } );
		object.With( "projectile", [&]( Object &projectile ) { ReadProjectile( projectile, fire ); } );
		object.With( "spray", [&]( Object &spray )
		{
			ReadOffset( spray, "offset", fire.sprayOffset );
			spray.Read( "count", fire.sprayCount );
			spray.Read( "speed", fire.spraySpeed );
			spray.Read( "spread", fire.spraySpread );
			spray.With( "visual", [&]( Object &visual )
			{
				visual.Read( "sprite", fire.spraySprite );
				visual.Read( "model", fire.spraySprite );
			});
		});
		object.With( "extra_ai_sound", [&]( Object &sound )
		{
			std::vector<std::string> names;
			if( sound.Read( "type", names ))
			{
				fire.aiSound = 0;
				for( const std::string &name : names )
				{
					int bit = 0;
					if( FindName( AI_SOUNDS, name, bit ))
						fire.aiSound |= bit;
					else
						sound.Error( "type", "has an unknown value" );
				}
			}
			sound.Read( "time", fire.aiSoundTime );
		});
	}

	void ReadIdle( Object &object, const char *key, std::vector<weapon_idle_t> &result )
	{
		const Value *value = object.Find( key );
		if( !value )
			return;
		const auto readOne = [&]( Object &item )
		{
			weapon_idle_t idle;
			idle.sound.channel = STATIC_CHANNEL;
			item.Read( "anim", idle.anim );
			item.Read( "chance", idle.chance );
			item.Read( "duration", idle.time );
			ReadSound( item, "sound", idle.sound );
			result.push_back( idle );
		};
		result.clear();
		if( value->IsObject( ))
			object.With( key, readOne );
		else if( value->IsArray( ))
			ForEachObject( object, key, readOne );
		else if( !value->IsNull( ))
			object.Error( key, "must be a list" );
	}

	void ReadDeploy( Object &object, weapon_deploy_t &deploy )
	{
		object.Read( "anim", deploy.anim );
		object.Read( "duration", deploy.duration );
		object.Read( "idle_delay", deploy.idleDelay );
		ReadSound( object, "sound", deploy.sound );
	}

	void ReadReload( Object &object, weapon_reload_t &reload )
	{
		if( const Value *anim = object.Find( "anim" ))
		{
			reload.anims.clear();
			if( anim->IsInt() && anim->GetInt() >= 0 )
				reload.anims.push_back( { anim->GetInt(), 1.0f } );
			else if( anim->IsArray( ))
			{
				for( const Value &item : anim->GetArray( ))
				{
					if( item.IsInt( ))
						reload.anims.push_back( { item.GetInt(), 1.0f } );
				}
				ForEachObject( object, "anim", [&]( Object &item )
				{
					weapon_reload_t::anim_t entry = { 0, 1.0f };
					item.Read( "anim", entry.anim );
					item.Read( "chance", entry.chance );
					reload.anims.push_back( entry );
				});
			}
			else if( !anim->IsInt( ))
				object.Error( "anim", "must be an integer or a list" );
		}
		object.Read( "duration", reload.duration );
		object.Read( "attack_delay", reload.attackDelay );
		object.Read( "idle_delay", reload.idleDelay );
		object.Read( "wait_for_recoil", reload.waitForRecoil );
		object.Read( "laser_suspend_time", reload.laserSuspend );
		object.Read( "ammo_count", reload.ammoCount );
		object.Read( "ammo_count_min", reload.ammoCountMin );
		ReadSound( object, "sound", reload.sound );
	}

	void ReadReloadPart( Object &object, weapon_reload_part_t &part )
	{
		object.Read( "anim", part.anim );
		object.Read( "duration", part.duration );
		if( object.Find( "attacK_delay" ))	// written like this in one of the ready-made files
			object.Read( "attacK_delay", part.attackDelay );
		object.Read( "attack_delay", part.attackDelay );
		object.Read( "idle_delay", part.idleDelay );
		ReadSound( object, "sound", part.sound );
	}

	void ReadModeSwitch( Object &object, weapon_mode_switch_t &mode )
	{
		object.Read( "anim", mode.anim );
		object.Read( "attack_delay", mode.attackDelay );
		object.Read( "body_switch_delay", mode.bodyDelay );
		object.Read( "mode_switch_delay", mode.modeDelay );
		object.Read( "end_anim", mode.endAnim );
		object.Read( "end_anim_duration", mode.endAnimDuration );
	}

	void ReadRecharge( Object &object, weapon_recharge_t &recharge )
	{
		object.Read( "interval", recharge.interval );
		object.Read( "delay_after_fire", recharge.delayAfterFire );
		object.Read( "only_when_deployed", recharge.onlyDeployed );
		ReadSound( object, "sound", recharge.sound );
	}

	struct layer_t
	{
		const Value	*value;
		std::string	file;
		std::string	path;
		bool		isBase;
	};

	// Reads one weapon from several descriptions, the later ones change values of the former.
	class TemplateReader
	{
	public:
		TemplateReader( std::vector<layer_t> layers, config::ErrorList &errors, std::set<std::string> &reported ) :
			m_layers( std::move( layers )), m_errors( errors ), m_reported( reported ) {}

		weapon_template_t Read()
		{
			weapon_template_t t;
			SetChannels( t );

			// The alternative attack takes over everything it doesn't set itself. So its values come after all of the main attack,
			// those with an empty clip after those with a filled one.
			ReadPart( "fire", t.fire[0], []( Object &object, weapon_fire_t &fire ) { ReadFire( object, fire, false ); } );
			t.fire[1] = t.fire[0];
			t.fire[1].semiauto = false;
			ReadPart( "alt_fire", t.fire[1], []( Object &object, weapon_fire_t &fire ) { ReadFire( object, fire, true ); } );

			ReadStates( "deploy", "alt_deploy", t.deploy, ReadDeploy );
			ReadStates( "reload", "alt_reload", t.reload, ReadReload );
			ReadStates( "start_reload", "alt_start_reload", t.startReload, ReadReloadPart );
			ReadStates( "end_reload", "alt_end_reload", t.endReload, ReadReloadPart );
			ReadModes( "reload_substitute", "alt_reload_substitute", t.reloadSubstitute, ReadReloadPart );
			ReadPart( "holster", t.holster, []( Object &object, weapon_holster_t &holster )
			{
				if( object.Read( "anim", holster.anim ))
					holster.animEmpty = holster.anim;
				object.Read( "anim_empty", holster.animEmpty );
				object.Read( "attack_delay", holster.attackDelay );
			});
			ReadModes( "recharge", "recharge_alt", t.recharge, ReadRecharge );
			ReadModes( "switch_mode", "switch_mode_back", t.modeSwitch, ReadModeSwitch );
			ReadIdles( t );
			for( const layer_t &layer : m_layers )
				ReadCommon( layer, t );
			t.ignored = std::move( m_ignored );
			return t;
		}

	private:
		static void SetChannels( weapon_template_t &t )
		{
			weapon_fire_t &fire = t.fire[0];
			for( weapon_sound_t *sound : { &fire.sound, &fire.emptySound, &fire.chargeSound, &fire.cooldownSound, &t.recharge[0].sound, &t.laserOnSound, &t.laserOffSound } )
				sound->channel = WEAPON_CHANNEL;
			for( weapon_sound_t *sound : { &fire.soundAdditional, &fire.hitBodySound, &fire.hitWallSound, &fire.pumpSound, &t.reload[0][0].sound, &t.endReload[0][0].sound,
				&t.zoomSound, &t.zoomSound2, &t.unzoomSound } )
				sound->channel = ITEM_CHANNEL;
		}

		// "key": null takes back everything that came before
		template <class T, class Function>
		void ReadPart( const char *key, T &result, const Function &function )
		{
			const T initial = result;
			for( const layer_t &layer : m_layers )
			{
				const auto member = layer.value->FindMember( key );
				if( member == layer.value->MemberEnd( ))
					continue;
				if( member->value.IsNull( ))
				{
					result = initial;
					continue;
				}
				context_t context = { layer.file, m_errors, m_reported, m_ignored };
				if( !member->value.IsObject( ))
				{
					context.Error( std::string( "\"" ) + key + "\" must be an object" );
					continue;
				}
				Object object( member->value, layer.path + key, context );
				function( object, result );
			}
		}

		template <class T, class Function>
		void ReadModes( const char *key, const char *altKey, T ( &result )[2], const Function &function )
		{
			ReadPart( key, result[0], function );
			result[1] = result[0];
			ReadPart( altKey, result[1], function );
		}

		template <class T, class Function>
		void ReadStates( const std::string &key, const std::string &altKey, T ( &result )[2][2], const Function &function )
		{
			ReadPart( key.c_str(), result[0][0], function );
			result[0][1] = result[0][0];
			ReadPart(( key + "_empty" ).c_str(), result[0][1], function );
			result[1][0] = result[0][0];
			ReadPart( altKey.c_str(), result[1][0], function );
			result[1][1] = result[0][1];
			ReadPart( altKey.c_str(), result[1][1], function );
			ReadPart(( altKey + "_empty" ).c_str(), result[1][1], function );
		}

		bool ReadIdleList( const char *key, std::vector<weapon_idle_t> &result )
		{
			bool found = false;
			for( const layer_t &layer : m_layers )
			{
				const auto member = layer.value->FindMember( key );
				if( member == layer.value->MemberEnd( ))
					continue;
				found = !member->value.IsNull();
				context_t context = { layer.file, m_errors, m_reported, m_ignored };
				Object object( *layer.value, layer.path, context );
				ReadIdle( object, key, result );
				// only this key is of interest here
				object.IgnoreRest();
			}
			return found;
		}

		void ReadIdles( weapon_template_t &t )
		{
			ReadIdleList( "idle", t.idle[0][0] );
			std::vector<weapon_idle_t> list;
			const bool mainEmpty = ReadIdleList( "idle_empty", list );
			t.idle[0][1] = mainEmpty ? list : t.idle[0][0];
			const bool alt = ReadIdleList( "alt_idle", list );
			t.idle[1][0] = alt ? list : t.idle[0][0];
			t.idle[1][1] = ReadIdleList( "alt_idle_empty", list ) ? list : alt ? t.idle[1][0] : t.idle[0][1];
		}

		void ReadCommon( const layer_t &layer, weapon_template_t &t )
		{
			context_t context = { layer.file, m_errors, m_reported, m_ignored };
			Object object( *layer.value, layer.path, context );
			int fields = 0;
			const auto common = [&]( bool found, int field ) { if( found ) fields |= field; };

			common( object.Read( "view_model", t.viewModel ), weapon_template_t::FIELD_VIEW_MODEL );
			common( object.Read( "world_model", t.worldModel ), weapon_template_t::FIELD_WORLD_MODEL );
			common( object.Read( "player_model", t.playerModel ), weapon_template_t::FIELD_PLAYER_MODEL );
			common( object.Read( "player_anim_ext", t.animExt ), weapon_template_t::FIELD_ANIM_EXT );
			common( object.Read( "priority", t.priority ), weapon_template_t::FIELD_PRIORITY );
			common( object.Read( "world_model_sequence", t.worldSequence ), weapon_template_t::FIELD_WORLD_SEQUENCE );
			common( object.Read( "world_model_animated", t.worldAnimated ), weapon_template_t::FIELD_WORLD_SEQUENCE );
			common( object.Read( "ammo_name", t.ammo ), weapon_template_t::FIELD_AMMO );
			common( object.Read( "secondary_ammo_name", t.ammo2 ), weapon_template_t::FIELD_AMMO2 );
			common( object.Read( "ammo_amount", t.ammoAmount ), weapon_template_t::FIELD_AMOUNT );
			if( object.Read( "max_clip", t.maxClip ))
			{
				fields |= weapon_template_t::FIELD_MAX_CLIP;
				t.maxClip = t.maxClip > 0 ? std::min( t.maxClip, 500 ) : -1;
			}
			std::vector<std::string> sounds;
			if( object.Read( "model_sounds", sounds ))
				t.modelSounds.insert( t.modelSounds.end(), sounds.begin(), sounds.end( ));

			for( const char *key : { "empty_sound", "use_standard_empty_sound" } )
			{
				if( !object.Find( key ))
					continue;
				fields |= weapon_template_t::FIELD_EMPTY_SOUND;
				for( weapon_fire_t &fire : t.fire )
				{
					if( !std::strcmp( key, "empty_sound" ))
					{
						fire.standardEmptySound = false;
						ReadSound( object, key, fire.emptySound );
					}
					else
						object.Read( key, fire.standardEmptySound );
				}
			}

			int number = t.secondary;
			if( object.Read( "secondary_attack", SECONDARIES, number ))
			{
				t.secondary = static_cast<weapon_template_t::secondary_t>( number );
				fields |= weapon_template_t::FIELD_SECONDARY;
			}

			bool behavior = false;
			for( const char *key : { "fire", "alt_fire", "idle", "idle_empty", "alt_idle", "alt_idle_empty", "deploy", "deploy_empty", "alt_deploy", "alt_deploy_empty",
				"reload", "reload_empty", "alt_reload", "alt_reload_empty", "start_reload", "start_reload_empty", "alt_start_reload", "alt_start_reload_empty",
				"end_reload", "end_reload_empty", "alt_end_reload", "alt_end_reload_empty", "reload_substitute", "alt_reload_substitute", "recharge", "recharge_alt",
				"switch_mode", "switch_mode_back", "holster" } )
				behavior |= object.Find( key ) != nullptr;	// read above

			bool scratch = false;
			behavior |= object.Read( "from_scratch", scratch );
			t.complete |= layer.isBase || scratch;
			behavior |= object.Read( "reload_autostart", t.autoReload );
			behavior |= object.Read( "start_in_alt_mode", t.startInAltMode );
			behavior |= object.Read( "exhaustible", t.exhaustible );
			behavior |= object.Read( "prevent_jump", t.preventJump );
			behavior |= object.Read( "mirror_viewmodel", t.mirrorViewModel );
			const bool body = object.Read( "viewmodel_body", t.viewBody[0] );
			if( body )
				t.viewBody[1] = t.viewBody[0];
			behavior |= object.Read( "viewmodel_body_alt", t.viewBody[1] ) || body;

			if( const Value *manual = object.Find( "manual_reload" ))
			{
				behavior = true;
				if( !manual->IsObject( ))
					object.Read( "manual_reload", t.manualReload );
				else
				{
					t.manualReload = true;
					object.With( "manual_reload", [&]( Object &part )
					{
						part.Read( "continue_on_deploy", t.manualReloadContinue );
						part.Read( "restart_on_deploy", t.manualReloadRestart );
					});
				}
			}
			behavior |= object.Find( "ammo_to_viewmodel_body" ) != nullptr;
			object.With( "ammo_to_viewmodel_body", [&]( Object &part )
			{
				const Value &list = *object.Find( "ammo_to_viewmodel_body" );
				for( auto member = list.MemberBegin(); member != list.MemberEnd(); ++member )
					part.Read( member->name.GetString(), t.ammoToBody[std::atoi( member->name.GetString( ))] );
			});
			behavior |= object.Find( "switch_mode_common" ) != nullptr;
			object.With( "switch_mode_common", [&]( Object &part ) { part.Read( "toggle_laser_spot", t.toggleLaser ); } );
			behavior |= object.Find( "laser_spot" ) != nullptr;
			object.With( "laser_spot", [&]( Object &part )
			{
				part.Read( "start_on", t.laserStartOn );
				part.Read( "attract_rockets", t.laserAttractsRockets );
				part.Read( "check_active_rockets", t.laserChecksRockets );
				part.Read( "scale", t.laserScale );
				ReadSound( part, "activation_sound", t.laserOnSound );
				ReadSound( part, "deactivation_sound", t.laserOffSound );
			});
			behavior |= object.Find( "zoom" ) != nullptr;
			object.With( "zoom", [&]( Object &part )
			{
				part.Read( "fov", t.zoomFov );
				part.Read( "fov2", t.zoomFov2 );
				part.Read( "reset_on_fire", t.zoomResetOnFire );
				part.Read( "resume_after_reset", t.zoomResume );
				part.Read( "hide_viewmodel", t.zoomHidesViewModel );
				ReadSound( part, "sound", t.zoomSound );
				ReadSound( part, "sound2", t.zoomSound2 );
				ReadSound( part, "unzoom_sound", t.unzoomSound );
				part.With( "fade", [&]( Object &fade )
				{
					fade.Read( "fade_time", t.zoomFade );
					fade.Read( "hold_time", t.zoomFadeHold );
					fade.Read( "alpha", t.zoomFadeAlpha );
					const Value *color = fade.Find( "color" );
					if( color && ( color->IsString() || color->IsUint() ||
						( color->IsArray() && color->Size() == 3 && ( *color )[0].IsInt() && ( *color )[1].IsInt() && ( *color )[2].IsInt( ))))
						config::ParseColor( *color, t.zoomFadeColor );
				});
			});

			if( !layer.isBase )
			{
				t.fields |= fields;
				t.behavior |= behavior;
			}
		}

		std::vector<layer_t> m_layers;
		config::ErrorList &m_errors;
		std::set<std::string> &m_reported;
		std::set<std::string> m_ignored;
	};

	// The description and what is different in multiplayer. The layers point into the documents.
	void AddLayers( std::vector<layer_t> &layers, const Value &value, const std::string &file, const std::string &path, bool isBase, bool multiplayer,
		std::deque<rapidjson::Document> &documents )
	{
		rapidjson::Document &main = documents.emplace_back();
		main.CopyFrom( value, main.GetAllocator( ));
		layers.push_back( { &main, file, path, isBase } );
		if( !main.HasMember( "multiplayer" ))
			return;
		if( multiplayer && main["multiplayer"].IsObject( ))
		{
			rapidjson::Document &extra = documents.emplace_back();
			extra.CopyFrom( main["multiplayer"], extra.GetAllocator( ));
			layers.push_back( { &extra, file, path + "multiplayer.", isBase } );
		}
		main.RemoveMember( "multiplayer" );
	}

	// what is left of the usual weapon if the file starts from scratch
	void KeepAppearance( rapidjson::Document &document )
	{
		static const std::set<std::string_view> KEPT = { "view_model", "world_model", "player_model", "player_anim_ext", "priority", "idle", "deploy" };
		for( auto member = document.MemberBegin(); member != document.MemberEnd(); )
			member = KEPT.count( member->name.GetString( )) ? member + 1 : document.EraseMember( member );
	}
}

float weapon_spread_t::NextInaccuracy( float current, int shots, float sinceLastShot ) const
{
	float result = current;
	switch( type )
	{
	case QUBIC:
		result = (float)shots * shots * shots * factor + inaccuracy + shift;
		break;
	case QUADRATIC:
		result = (float)shots * shots * factor + inaccuracy + shift;
		break;
	case RECOVERING:
		if( sinceLastShot >= 0.0f )
			result = current + ( recovery - sinceLastShot ) * factor;
		break;
	default:
		break;
	}
	return std::clamp( result, std::min( inaccuracy, max ), std::max( inaccuracy, max ));
}

void weapon_template_t::ForEachSound( const std::function<void( const weapon_sound_t & )> &visitor ) const
{
	for( int alt = 0; alt < 2; alt++ )
	{
		const weapon_fire_t &f = fire[alt];
		for( const weapon_sound_t *sound : { &f.sound, &f.soundAdditional, &f.hitBodySound, &f.hitWallSound, &f.emptySound, &f.chargeSound, &f.cooldownSound, &f.pumpSound, &recharge[alt].sound } )
			visitor( *sound );
		visitor( reloadSubstitute[alt].sound );
		for( int empty = 0; empty < 2; empty++ )
		{
			visitor( deploy[alt][empty].sound );
			visitor( reload[alt][empty].sound );
			visitor( startReload[alt][empty].sound );
			visitor( endReload[alt][empty].sound );
			for( const weapon_idle_t &entry : idle[alt][empty] )
				visitor( entry.sound );
		}
	}
	for( const weapon_sound_t *sound : { &laserOnSound, &laserOffSound, &zoomSound, &zoomSound2, &unzoomSound } )
		visitor( *sound );
}

static bool ReadWeapon( const std::string &weapon, const Value *value, const std::string &file, const std::string &path, bool multiplayer,
	const CWeaponTemplates::BaseFinder &base, config::ErrorList &errors, std::set<std::string> &reported, weapon_template_t &result )
{
	std::deque<rapidjson::Document> documents;
	std::vector<layer_t> layers;
	rapidjson::Document baseDocument;
	const char *baseText = base ? base( weapon ) : nullptr;
	if( baseText && config::ParseJson( baseDocument, baseText, nullptr, weapon, errors ) && baseDocument.IsObject( ))
	{
		if( value && value->HasMember( "from_scratch" ) && ( *value )["from_scratch"].IsTrue( ))
			KeepAppearance( baseDocument );
		AddLayers( layers, baseDocument, weapon, "", true, multiplayer, documents );
	}
	if( value )
		AddLayers( layers, *value, file, path, false, multiplayer, documents );
	if( layers.empty( ))
		return false;

	result = TemplateReader( std::move( layers ), errors, reported ).Read();
	result.weapon = weapon;
	return true;
}

bool CWeaponTemplates::Read( std::string_view text, std::string_view fileName, bool multiplayer, const FileReader &reader, const BaseFinder &base, config::ErrorList &errors )
{
	rapidjson::Document document;
	if( !config::ParseJson( document, text, nullptr, fileName, errors ))
		return false;
	if( !document.IsObject( ))
	{
		errors.Add( fileName, 0, "must contain an object" );
		return false;
	}

	std::set<std::string> reported;
	for( auto member = document.MemberBegin(); member != document.MemberEnd(); ++member )
	{
		const std::string weapon = member->name.GetString();
		std::string file( fileName ), path = weapon + ".";
		rapidjson::Document single;
		const Value *value = &member->value;
		if( value->IsString( ))
		{
			file = std::string( "templates/weapons/" ) + value->GetString();
			if( file.size() < 5 || file.compare( file.size() - 5, 5, ".json" ))
				file += ".json";
			path.clear();
			std::string content;
			if( !reader || !reader( file, content ))
			{
				errors.Add( fileName, 0, "\"" + weapon + "\": there is no file " + file );
				continue;
			}
			if( !config::ParseJson( single, content, nullptr, file, errors ))
				continue;
			value = &single;
		}
		if( !value->IsObject( ))
		{
			errors.Add( file, 0, "\"" + weapon + "\" must be an object or the name of a file" );
			continue;
		}
		weapon_template_t result;
		if( ReadWeapon( weapon, value, file, path, multiplayer, base, errors, reported, result ))
			m_templates[weapon] = std::move( result );
	}
	return true;
}

void CWeaponTemplates::AddBase( const std::string &weapon, bool multiplayer, const BaseFinder &base, config::ErrorList &errors )
{
	std::set<std::string> reported;
	weapon_template_t result;
	if( ReadWeapon( weapon, nullptr, "", "", multiplayer, base, errors, reported, result ))
	{
		result.behavior = true;
		m_templates[weapon] = std::move( result );
	}
}

const weapon_template_t *CWeaponTemplates::Find( std::string_view weapon ) const
{
	const auto entry = m_templates.find( weapon );
	return entry != m_templates.end() ? &entry->second : nullptr;
}
