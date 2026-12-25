/*
caption_file.cpp - subtitles of sentences and sounds, read from text files (format of halflife-featureful)
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "caption_file.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>

namespace
{
	bool IsSpace( char c )
	{
		return c == ' ' || c == '\t' || c == '\r';
	}

	std::string_view Trim( std::string_view text )
	{
		while( !text.empty() && IsSpace( text.front( ))) text.remove_prefix( 1 );
		while( !text.empty() && IsSpace( text.back( ))) text.remove_suffix( 1 );
		return text;
	}

	// takes the first word from the line
	std::string_view NextWord( std::string_view &line )
	{
		line = Trim( line );
		size_t end = 0;
		while( end < line.size() && !IsSpace( line[end] ))
			end++;
		const std::string_view word = line.substr( 0, end );
		line = Trim( line.substr( end ));
		return word;
	}

	std::string ToLower( std::string_view text )
	{
		std::string result( text );
		for( char &c : result )
			c = (char)tolower( (unsigned char)c );
		return result;
	}

	bool IsProfileName( std::string_view word )
	{
		return word.size() == 2 && word[0] >= 'a' && word[0] <= 'z' && word[1] >= 'a' && word[1] <= 'z';
	}

	bool ReadColor( std::string_view line, caption_color_t &color )
	{
		int *channels[] = { &color.r, &color.g, &color.b };
		for( int *channel : channels )
		{
			if( !config::ParseInteger( std::string( NextWord( line )), *channel ) || *channel < 0 || *channel > 255 )
				return false;
		}
		return line.empty() || line[0] == '/';
	}

	// calls function( line, number ) for every line with content
	template<typename F>
	void ForEachLine( std::string_view text, F &&function )
	{
		if( text.substr( 0, 3 ) == "\xEF\xBB\xBF" )
			text.remove_prefix( 3 );

		for( int number = 1; !text.empty(); number++ )
		{
			const size_t end = text.find( '\n' );
			const std::string_view line = Trim( text.substr( 0, end ));
			text.remove_prefix( end == std::string_view::npos ? text.size() : end + 1 );
			if( !line.empty() && line[0] != '/' )
				function( line, number );
		}
	}
}

void CCaptionFile::Clear()
{
	m_profiles.clear();
	m_captions.clear();
}

void CCaptionFile::ReadProfiles( std::string_view text, std::string_view fileName, config::ErrorList &errors )
{
	ForEachLine( text, [&]( std::string_view line, int number )
	{
		const std::string name( NextWord( line ));
		caption_color_t color;
		if( !IsProfileName( name ))
			errors.Add( fileName, number, "\"" + name + "\": the name of a profile must have two lowercase letters" );
		else if( !ReadColor( line, color ))
			errors.Add( fileName, number, "\"" + name + "\" needs three numbers from 0 to 255" );
		else
			m_profiles[name] = color;
	});
}

void CCaptionFile::ReadCaptions( std::string_view text, std::string_view fileName, config::ErrorList &errors )
{
	ForEachLine( text, [&]( std::string_view line, int number )
	{
		const std::string name( NextWord( line ));

		// older files have the profiles between the captions
		if( IsProfileName( name ))
		{
			caption_color_t color;
			if( ReadColor( line, color ))
				m_profiles[name] = color;
			else
				errors.Add( fileName, number, "\"" + name + "\" needs three numbers from 0 to 255" );
			return;
		}

		caption_t caption;
		std::string_view word = NextWord( line );
		while( !word.empty() && ( isdigit( (unsigned char)word[0] ) || ( word.size() > 1 && ( word[0] == '!' || word[0] == '^' ))))
		{
			// a number without a sign is an old way to write the delay
			const bool sign = !isdigit( (unsigned char)word[0] );
			const float value = std::clamp( (float)atof( std::string( word.substr( sign ? 1 : 0 )).c_str( )), 0.0f, 60.0f );
			( word[0] == '!' ? caption.duration : caption.delay ) = value;
			word = NextWord( line );
		}

		if( !IsProfileName( word ))
		{
			errors.Add( fileName, number, "\"" + name + "\" needs a profile with two lowercase letters before the text" );
			return;
		}
		if( line.empty( ))
		{
			errors.Add( fileName, number, "\"" + name + "\" has no text" );
			return;
		}

		const auto profile = m_profiles.find( std::string( word ));
		if( profile != m_profiles.end( ))
			caption.color = profile->second;
		else
			errors.Add( fileName, number, "\"" + name + "\": unknown profile \"" + std::string( word ) + "\"" );

		caption.text = line;
		m_captions[ToLower( name )] = std::move( caption );
	});
}

const caption_t *CCaptionFile::Find( std::string_view name ) const
{
	const auto entry = m_captions.find( ToLower( name ));
	return entry != m_captions.end() ? &entry->second : nullptr;
}
