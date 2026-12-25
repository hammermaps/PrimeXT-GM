/*
material_set.cpp - physical materials: sounds, decals and particles of a surface, read from text and JSON files
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "material_set.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>

namespace
{
	// "ladder", "wade", "slosh" and "flesh" are used by the game itself, a mod may not have them in its file
	const char *BUILTIN = R"(
		"default" { "type" "C" "impact_decal" "shot"
			"impact_sound" "debris/concrete1.wav" "debris/concrete2.wav" "debris/concrete3.wav" "debris/concrete4.wav"
			"step_sound" "player/pl_step1.wav" "player/pl_step2.wav" "player/pl_step3.wav" "player/pl_step4.wav" }
		"slosh" { "type" "S" "impact_decal" "shot"
			"impact_sound" "player/pl_slosh1.wav" "player/pl_slosh2.wav" "player/pl_slosh3.wav" "player/pl_slosh4.wav"
			"step_sound" "player/pl_slosh1.wav" "player/pl_slosh2.wav" "player/pl_slosh3.wav" "player/pl_slosh4.wav" }
		"flesh" { "type" "F" "impact_decal" "shot"
			"impact_sound" "weapons/bullet_hit1.wav" "weapons/bullet_hit2.wav" }
		"wade" { "impact_decal" "shot" "step_volume" "0.65" "0.65" "step_time" "600" "600"
			"step_sound" "player/pl_wade1.wav" "player/pl_wade3.wav" "player/pl_wade2.wav" "player/pl_wade4.wav" }
		"ladder" { "impact_decal" "shot" "step_volume" "0.35" "0.35" "step_time" "350" "350"
			"step_sound" "player/pl_ladder1.wav" "player/pl_ladder2.wav" "player/pl_ladder3.wav" "player/pl_ladder4.wav" }
	)";

	const char *SCHEMA = R"({
		"type": "object",
		"definitions": {
			"volume": { "type": "number", "minimum": 0, "maximum": 1 },
			"sounds": { "type": "array", "maxItems": 8, "items": { "type": "string", "minLength": 1, "maxLength": 63 } },
			"color": { "type": ["array", "string"] },
			"letter": { "type": "string", "minLength": 1, "maxLength": 1 },
			"pace": {
				"type": "object",
				"properties": { "volume": { "$ref": "#/definitions/volume" }, "time": { "type": "integer", "minimum": 1 } },
				"additionalProperties": false
			},
			"step": {
				"type": "object",
				"properties": {
					"right": { "$ref": "#/definitions/sounds" },
					"left": { "$ref": "#/definitions/sounds" },
					"walking": { "$ref": "#/definitions/pace" },
					"running": { "$ref": "#/definitions/pace" },
					"skip_some_steps": { "type": "boolean" }
				},
				"additionalProperties": false
			},
			"hit": {
				"type": "object",
				"properties": {
					"waves": { "$ref": "#/definitions/sounds" },
					"volume": { "$ref": "#/definitions/volume" },
					"volume_bar": { "$ref": "#/definitions/volume" },
					"attenuation": { "type": ["number", "string"], "minimum": 0, "maximum": 4 },
					"allow_wallpuff": { "type": "boolean" },
					"allow_weapon_sparks": { "type": "boolean" },
					"play_sparks": { "type": "boolean" },
					"wallpuff_color": { "$ref": "#/definitions/color" },
					"impact_particle_color": { "$ref": "#/definitions/color" }
				},
				"additionalProperties": false
			}
		},
		"properties": {
			"materials": {
				"type": "object",
				"additionalProperties": {
					"type": "object",
					"properties": { "step": { "$ref": "#/definitions/step" }, "hit": { "$ref": "#/definitions/hit" } },
					"additionalProperties": false
				}
			},
			"ladder_step": { "$ref": "#/definitions/step" },
			"wade_step": { "$ref": "#/definitions/step" },
			"default_material": { "$ref": "#/definitions/letter" },
			"default_step_material": { "$ref": "#/definitions/letter" },
			"slosh_material": { "$ref": "#/definitions/letter" },
			"flesh_material": { "$ref": "#/definitions/letter" },
			"wallpuff_color": { "$ref": "#/definitions/color" },
			"wallpuff_alpha": {},
			"impact_particle_color": { "$ref": "#/definitions/color" }
		},
		"additionalProperties": false
	})";

	bool SameName( std::string_view a, std::string_view b )
	{
		return a.size() == b.size() && std::equal( a.begin(), a.end(), b.begin(), []( unsigned char x, unsigned char y )
		{
			return tolower( x ) == tolower( y );
		});
	}

	struct token_t
	{
		std::string	text;
		int			line = 0;
		bool		quoted = false;

		bool Is( const char *symbol ) const { return !quoted && text == symbol; }
	};

	std::vector<token_t> Tokenize( std::string_view text )
	{
		std::vector<token_t> tokens;
		int line = 1;

		for( size_t i = 0; i < text.size(); )
		{
			const char c = text[i];
			if( c == '\n' )
				line++;
			if( isspace( (unsigned char)c ) || c == '\0' )
			{
				i++;
				continue;
			}
			if( c == '/' && i + 1 < text.size() && text[i + 1] == '/' )
			{
				while( i < text.size() && text[i] != '\n' )
					i++;
				continue;
			}

			token_t token;
			token.line = line;
			if( c == '"' )
			{
				token.quoted = true;
				for( i++; i < text.size() && text[i] != '"' && text[i] != '\n'; i++ )
					token.text += text[i];
				if( i < text.size() && text[i] == '"' )
					i++;
			}
			else if( c == '{' || c == '}' )
			{
				token.text = c;
				i++;
			}
			else
			{
				for( ; i < text.size() && !isspace( (unsigned char)text[i] ) && text[i] != '{' && text[i] != '}' && text[i] != '"'; i++ )
					token.text += text[i];
			}
			tokens.push_back( token );
		}
		return tokens;
	}

	bool IsProperty( const std::string &name )
	{
		static const char *names[] = { "type", "base", "impact_decal", "impact_parts", "impact_sound", "step_sound", "step_volume", "step_time",
			"impact_volume", "impact_attenuation", "crowbar_volume", "impact_sparks" };
		return std::any_of( std::begin( names ), std::end( names ), [&]( const char *other ) { return SameName( name, other ); });
	}

	float ToFloat( const std::string &text, float min, float max )
	{
		return std::clamp( (float)atof( text.c_str( )), min, max );
	}

	std::vector<std::string> ToStrings( const rapidjson::Value &list )
	{
		std::vector<std::string> result;
		for( const rapidjson::Value &entry : list.GetArray( ))
			result.emplace_back( entry.GetString( ));
		return result;
	}

	void ReadPace( const rapidjson::Value &step, const char *name, physical_material_t &material, int index )
	{
		const auto pace = step.FindMember( name );
		if( pace == step.MemberEnd( ))
			return;

		const auto volume = pace->value.FindMember( "volume" );
		const auto time = pace->value.FindMember( "time" );
		if( volume != pace->value.MemberEnd( ))
			material.stepVolume[index] = volume->value.GetFloat();
		if( time != pace->value.MemberEnd( ))
			material.stepTime[index] = time->value.GetInt();
	}

	// sounds in the order right, left, right, left
	std::vector<std::string> ReadSteps( const rapidjson::Value &step, physical_material_t &material )
	{
		ReadPace( step, "walking", material, 0 );
		ReadPace( step, "running", material, 1 );

		const auto right = step.FindMember( "right" );
		const auto left = step.FindMember( "left" );
		std::vector<std::string> feet[2], result;
		if( right != step.MemberEnd( )) feet[0] = ToStrings( right->value );
		if( left != step.MemberEnd( )) feet[1] = ToStrings( left->value );
		if( feet[0].empty( )) feet[0] = feet[1];
		if( feet[1].empty( )) feet[1] = feet[0];

		for( size_t i = 0; i < std::max( feet[0].size(), feet[1].size( )); i++ )
		{
			result.push_back( feet[0][i % feet[0].size()] );
			result.push_back( feet[1][i % feet[1].size()] );
		}
		return result;
	}

	// the names of sound/materials.txt have no prefixes and only 12 characters
	std::string TextureKey( std::string_view name )
	{
		if( name.size() > 2 && ( name[0] == '-' || name[0] == '+' ))
			name.remove_prefix( 2 );
		if( !name.empty() && ( name[0] == '{' || name[0] == '!' || name[0] == '~' || name[0] == ' ' ))
			name.remove_prefix( 1 );

		std::string key( name.substr( 0, 12 ));
		for( char &c : key )
			c = (char)toupper( (unsigned char)c );
		return key;
	}
}

CMaterialSet::CMaterialSet( SoundFilter soundExists ) : m_soundExists( std::move( soundExists ))
{
	config::ErrorList errors;
	ReadBlocks( BUILTIN, "built-in materials", errors );
}

int CMaterialSet::Find( std::string_view name ) const
{
	for( size_t i = 0; i < m_materials.size(); i++ )
	{
		if( SameName( m_materials[i].name, name ))
			return (int)i;
	}
	return -1;
}

int CMaterialSet::FindType( char type ) const
{
	for( size_t i = 0; type && i < m_materials.size(); i++ )
	{
		if( m_materials[i].types.find( type ) != std::string::npos )
			return (int)i;
	}
	return -1;
}

int CMaterialSet::FindTexture( std::string_view textureName ) const
{
	if( m_textures.empty( ))
		return -1;
	const auto entry = m_textures.find( TextureKey( textureName ));
	return entry != m_textures.end() ? FindType( entry->second ) : -1;
}

physical_material_t &CMaterialSet::Get( const std::string &name )
{
	const int index = Find( name );
	if( index >= 0 )
		return m_materials[index];

	m_materials.emplace_back();
	m_materials.back().name = name;
	return m_materials.back();
}

// a letter belongs to one material, the last one that wants it
void CMaterialSet::SetTypes( physical_material_t &material, const std::string &types )
{
	for( physical_material_t &other : m_materials )
	{
		if( &other == &material )
			continue;
		other.types.erase( std::remove_if( other.types.begin(), other.types.end(), [&]( char c ) { return types.find( c ) != std::string::npos; }), other.types.end( ));
	}
	material.types = types;
}

// keeps the old sounds if none of the new ones exists
void CMaterialSet::SetSounds( std::vector<std::string> &target, const std::vector<std::string> &sounds ) const
{
	std::vector<std::string> result;
	for( const std::string &sound : sounds )
	{
		if( result.size() < MAX_SOUNDS && ( !m_soundExists || m_soundExists( sound )))
			result.push_back( sound );
	}
	if( !result.empty( ))
		target = std::move( result );
}

bool CMaterialSet::ReadBlocks( std::string_view text, std::string_view fileName, config::ErrorList &errors )
{
	const std::vector<token_t> tokens = Tokenize( text );
	size_t i = 0;

	while( i < tokens.size( ))
	{
		const token_t &name = tokens[i];
		if( name.Is( "{" ) || name.Is( "}" ) || i + 1 >= tokens.size() || !tokens[i + 1].Is( "{" ))
		{
			errors.Add( fileName, name.line, "expected the name of a material and {, found \"" + name.text + "\"" );
			return false;
		}
		if( name.text.empty() || name.text.size() > 31 )
			errors.Add( fileName, name.line, "the name of a material must have 1 to 31 characters" );

		// a definition replaces an older one with the same name, but keeps its letter
		physical_material_t material;
		material.name = name.text.substr( 0, 31 );
		const int old = Find( material.name );
		std::string types = old >= 0 ? m_materials[old].types : std::string();

		for( i += 2; ; )
		{
			if( i >= tokens.size( ))
			{
				errors.Add( fileName, name.line, "\"" + name.text + "\" has no closing }" );
				return false;
			}
			if( tokens[i].Is( "}" ))
			{
				i++;
				break;
			}

			// all values up to the end of the line
			const token_t &key = tokens[i++];
			std::vector<std::string> values;
			while( i < tokens.size() && tokens[i].line == key.line && !tokens[i].Is( "}" ) && !tokens[i].Is( "{" ) && !IsProperty( tokens[i].text ))
				values.push_back( tokens[i++].text );

			if( !IsProperty( key.text ))
			{
				errors.Add( fileName, key.line, "unknown property \"" + key.text + "\"" );
				if( i < tokens.size() && tokens[i].Is( "{" ))
					return false;
				continue;
			}
			if( values.empty( ))
			{
				errors.Add( fileName, key.line, "\"" + key.text + "\" has no value" );
				continue;
			}

			const std::string &value = values[0];
			const std::string &second = values.back();	// one number for both paces is allowed
			if( SameName( key.text, "type" ))
				types = value;
			else if( SameName( key.text, "base" ))
			{
				const int base = Find( value );
				if( base < 0 )
				{
					errors.Add( fileName, key.line, "\"base\": there is no material \"" + value + "\" above this one" );
					continue;
				}
				material = m_materials[base];
				material.name = name.text.substr( 0, 31 );
				material.types.clear();
			}
			else if( SameName( key.text, "impact_decal" ))
				material.decal = value;
			else if( SameName( key.text, "impact_parts" ))
				material.parts.assign( values.begin(), values.begin() + std::min( values.size(), MAX_SOUNDS ));
			else if( SameName( key.text, "impact_sound" ))
				SetSounds( material.impactSounds, values );
			else if( SameName( key.text, "step_sound" ))
				SetSounds( material.stepSounds, values );
			else if( SameName( key.text, "step_volume" ))
			{
				material.stepVolume[0] = ToFloat( value, 0.0f, 1.0f );
				material.stepVolume[1] = ToFloat( second, 0.0f, 1.0f );
			}
			else if( SameName( key.text, "step_time" ))
			{
				material.stepTime[0] = (int)ToFloat( value, 50.0f, 5000.0f );
				material.stepTime[1] = (int)ToFloat( second, 50.0f, 5000.0f );
			}
			else if( SameName( key.text, "impact_volume" ))
				material.impactVolume = ToFloat( value, 0.0f, 1.0f );
			else if( SameName( key.text, "impact_attenuation" ))
				material.impactAttenuation = ToFloat( value, 0.0f, 4.0f );
			else if( SameName( key.text, "crowbar_volume" ))
				material.crowbarVolume = ToFloat( value, 0.0f, 1.0f );
			else if( SameName( key.text, "impact_sparks" ))
				material.impactSparks = atoi( value.c_str( )) != 0;
		}

		physical_material_t &target = Get( material.name );
		target = material;
		SetTypes( target, types );
	}
	return true;
}

bool CMaterialSet::ReadDefinitions( std::string_view text, std::string_view fileName, config::ErrorList &errors )
{
	return ReadBlocks( text, fileName, errors );
}

bool CMaterialSet::ReadJson( std::string_view text, std::string_view fileName, config::ErrorList &errors )
{
	rapidjson::Document document;
	if( !config::ParseJson( document, text, SCHEMA, fileName, errors ))
		return false;

	const auto letter = [&]( const char *name ) -> char
	{
		const auto member = document.FindMember( name );
		return member != document.MemberEnd() ? member->value.GetString()[0] : '\0';
	};
	const auto findLetter = [&]( const char *name ) -> int
	{
		const char type = letter( name );
		const int index = FindType( type );
		if( type && index < 0 )
			errors.Add( fileName, 0, std::string( name ) + ": there is no material '" + type + "'" );
		return index;
	};

	const auto materials = document.FindMember( "materials" );
	if( materials != document.MemberEnd( ))
	{
		for( const auto &entry : materials->value.GetObject( ))
		{
			const std::string type = entry.name.GetString();
			if( type.size() != 1 )
			{
				errors.Add( fileName, 0, "\"" + type + "\": the name of a material must be a single letter" );
				continue;
			}

			int index = FindType( type[0] );
			if( index < 0 )
			{
				physical_material_t material = m_materials[m_default];
				material.name = "type_" + type;
				material.stepSounds.clear();	// filled by Finish, the default for steps may be another material
				Get( material.name ) = material;
				index = Find( material.name );
				SetTypes( m_materials[index], type );
			}

			physical_material_t &material = m_materials[index];
			const auto step = entry.value.FindMember( "step" );
			if( step != entry.value.MemberEnd( ))
				SetSounds( material.stepSounds, ReadSteps( step->value, material ));

			const auto hit = entry.value.FindMember( "hit" );
			if( hit == entry.value.MemberEnd( ))
				continue;
			for( const auto &property : hit->value.GetObject( ))
			{
				const std::string_view key = property.name.GetString();
				const rapidjson::Value &value = property.value;
				if( key == "waves" )
					SetSounds( material.impactSounds, ToStrings( value ));
				else if( key == "volume" )
					material.impactVolume = value.GetFloat();
				else if( key == "volume_bar" )
					material.crowbarVolume = value.GetFloat();
				else if( key == "play_sparks" )
					material.impactSparks = value.GetBool();
				else if( key == "attenuation" )
				{
					if( value.IsNumber( ))
						material.impactAttenuation = value.GetFloat();
					else if( std::string_view( value.GetString( )) == "none" ) material.impactAttenuation = 0.0f;
					else if( std::string_view( value.GetString( )) == "norm" ) material.impactAttenuation = 0.8f;
					else if( std::string_view( value.GetString( )) == "static" ) material.impactAttenuation = 1.25f;
					else if( std::string_view( value.GetString( )) == "idle" ) material.impactAttenuation = 2.0f;
					else errors.Add( fileName, 0, type + ": unknown attenuation \"" + value.GetString() + "\"" );
				}
			}
		}
	}

	for( const char *name : { "ladder", "wade" } )
	{
		const auto step = document.FindMember(( std::string( name ) + "_step" ).c_str( ));
		if( step == document.MemberEnd( ))
			continue;
		physical_material_t &material = Get( name );
		SetSounds( material.stepSounds, ReadSteps( step->value, material ));
	}

	// the game looks for these two by their names
	for( const char *name : { "slosh", "flesh" } )
	{
		const int source = findLetter(( std::string( name ) + "_material" ).c_str( ));
		if( source < 0 || SameName( m_materials[source].name, name ))
			continue;
		physical_material_t material = m_materials[source];
		physical_material_t &target = Get( name );
		material.name = target.name;
		material.types = target.types;
		target = material;
	}

	const int standard = findLetter( "default_material" );
	if( standard >= 0 )
		m_default = standard;
	const int step = findLetter( "default_step_material" );
	if( step >= 0 )
		m_defaultStep = step;
	return true;
}

// "M DUCT_FLR01", one per line
void CMaterialSet::ReadTextureTypes( std::string_view text )
{
	size_t start = 0;
	while( start < text.size( ))
	{
		size_t end = text.find( '\n', start );
		if( end == std::string_view::npos )
			end = text.size();
		std::string_view line = text.substr( start, end - start );
		start = end + 1;

		line = line.substr( 0, line.find( "//" ));
		const auto word = [&line]()
		{
			size_t a = 0;
			while( a < line.size() && isspace( (unsigned char)line[a] )) a++;
			size_t b = a;
			while( b < line.size() && !isspace( (unsigned char)line[b] )) b++;
			const std::string_view result = line.substr( a, b - a );
			line.remove_prefix( b );
			return result;
		};

		const std::string_view type = word();
		const std::string_view name = word();
		if( type.size() == 1 && !name.empty( ))
			m_textures[TextureKey( name )] = (char)toupper( (unsigned char)type[0] );
	}
}

void CMaterialSet::Finish()
{
	const physical_material_t standard = m_materials[m_default];
	const physical_material_t step = m_materials[m_defaultStep >= 0 ? m_defaultStep : m_default];

	for( physical_material_t &material : m_materials )
	{
		if( material.impactSounds.empty( ))
			material.impactSounds = standard.impactSounds;
		if( material.stepSounds.empty( ))
			material.stepSounds = step.stepSounds.empty() ? standard.stepSounds : step.stepSounds;
		if( material.decal.empty( ))
			material.decal = standard.decal;
	}
}
