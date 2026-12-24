/*
foliage_profiles.h - which plants grow on which texture
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once
#include <stringlib.h>
#include <map>
#include <string>
#include <vector>

// Reads scripts/foliage.txt and maps/<map>_foliage.txt, the second one adds to the
// first one and wins. The renderer places the plants, the server only needs the models.
//
//   profile <name>
//   {
//       <model> <density> [smallest scale] [largest scale] [seed] [size of the groups]
//       include <profile> [factor of the density]
//   }
//   texture <texture> <profile|none> [factor of the density]
class CFoliageProfiles
{
public:
	struct plant_t
	{
		std::string	model;	// or the name of an included profile
		bool		include = false;
		float		density = 1.0f;	// plants per 1024 x 1024 units
		float		minScale = 1.0f;
		float		maxScale = 1.0f;
		int		seed = 1;
		float		groups = 0.0f;	// units, 0 is an even spread
	};

	struct texture_t
	{
		std::string	name;
		std::string	profile;
		float		density = 1.0f;
	};

	std::vector<texture_t>	textures;

	// returns an empty string or what is wrong
	std::string Parse( char *data )
	{
		char token[1024];
		std::vector<std::string> words;

		while(( data = COM_ParseFile( data, token )) != NULL )
		{
			const std::string command = token;
			data = ReadLine( data, words );

			if( !Q_stricmp( command.c_str(), "texture" ) && words.size() >= 2 )
			{
				texture_t entry;
				entry.name = words[0];
				entry.profile = Lower( words[1] );
				entry.density = Number( words, 2, 1.0f );
				bool known = false;
				for( texture_t &other : textures )
				{
					if( Q_stricmp( other.name.c_str(), entry.name.c_str( )))
						continue;
					other = entry;
					known = true;
				}
				if( !known )
					textures.push_back( entry );
			}
			else if( !Q_stricmp( command.c_str(), "profile" ) && !words.empty( ))
			{
				std::vector<plant_t> &plants = m_profiles[Lower( words[0] )];
				plants.clear();

				if( words.size() < 2 || words[1] != "{" )
				{
					if(( data = COM_ParseFile( data, token )) == NULL || token[0] != '{' )
						return "profile " + words[0] + " has no {";
				}
				while( true )
				{
					if(( data = COM_ParseFile( data, token )) == NULL )
						return "profile without }";
					if( token[0] == '}' )
						break;

					plant_t plant;
					plant.model = token;
					data = ReadLine( data, words );
					if( !Q_stricmp( token, "include" ) && !words.empty( ))
					{
						plant.include = true;
						plant.model = Lower( words[0] );
						plant.density = Number( words, 1, 1.0f );
					}
					else
					{
						plant.density = Number( words, 0, 1.0f );
						plant.minScale = Number( words, 1, 1.0f );
						plant.maxScale = Number( words, 2, plant.minScale );
						plant.seed = (int)Number( words, 3, float( plants.size() + 1 ));
						plant.groups = Number( words, 4, 0.0f );
					}
					plants.push_back( plant );
				}
			}
			else return "unknown line \"" + command + "\"";
		}
		return "";
	}

	// all plants of a profile, false if it doesn't exist
	bool Find( const std::string &profile, float density, std::vector<plant_t> &out, int depth = 0 ) const
	{
		const auto it = m_profiles.find( Lower( profile ));
		if( it == m_profiles.end() || depth > 8 )
			return false;

		bool found = true;
		for( plant_t plant : it->second )
		{
			if( plant.include )
			{
				found = Find( plant.model, density * plant.density, out, depth + 1 ) && found;
				continue;
			}
			plant.density *= density;
			out.push_back( plant );
		}
		return found;
	}

	std::vector<std::string> Models( void ) const
	{
		std::map<std::string, bool> models;
		for( const auto &profile : m_profiles )
		{
			for( const plant_t &plant : profile.second )
			{
				if( !plant.include )
					models[plant.model] = true;
			}
		}
		std::vector<std::string> out;
		for( const auto &model : models )
			out.push_back( model.first );
		return out;
	}

	std::vector<std::string> Names( void ) const
	{
		std::vector<std::string> out;
		for( const auto &profile : m_profiles )
			out.push_back( profile.first );
		return out;
	}

private:
	static std::string Lower( std::string text )
	{
		for( char &c : text )
		{
			if( c >= 'A' && c <= 'Z' )
				c += 'a' - 'A';
		}
		return text;
	}

	static float Number( const std::vector<std::string> &words, size_t num, float value )
	{
		return num < words.size() ? Q_atof( words[num].c_str( )) : value;
	}

	static char *ReadLine( char *data, std::vector<std::string> &words )
	{
		char token[1024];
		words.clear();
		while( data )
		{
			char *next = COM_ParseLine( data, token );
			if( !next || !token[0] )
				return next ? next : data;
			words.push_back( token );
			data = next;
		}
		return data;
	}

	std::map<std::string, std::vector<plant_t>> m_profiles;
};
