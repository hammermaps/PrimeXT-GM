/*
config_file.cpp - reading of optional configuration files (JSON and "name value" lists)
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "config_file.h"
#include <cstdio>
#include <algorithm>
#include <cctype>
#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <unordered_set>
#include <rapidjson/error/en.h>
#include <rapidjson/pointer.h>
#include <rapidjson/schema.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

namespace
{
	constexpr unsigned PARSE_FLAGS = rapidjson::kParseCommentsFlag | rapidjson::kParseTrailingCommasFlag;

	bool IsSpace( char c )
	{
		return c == ' ' || c == '\t' || c == '\r';
	}

	std::string_view SkipByteOrderMark( std::string_view text )
	{
		return text.substr( 0, 3 ) == "\xEF\xBB\xBF" ? text.substr( 3 ) : text;
	}

	bool ParseNumber( const std::string &text, float &value )
	{
		char *end = nullptr;
		value = std::strtof( text.c_str(), &end );
		return !text.empty() && end == text.c_str() + text.size() && std::isfinite( value );
	}

	char ToLower( char c )
	{
		return ( c >= 'A' && c <= 'Z' ) ? char( c + 'a' - 'A' ) : c;
	}

	template<typename TValue>	// the validator uses another allocator than a document
	std::string ValueToText( const TValue &value )
	{
		constexpr size_t MAX_LENGTH = 100;
		rapidjson::StringBuffer buffer;
		rapidjson::Writer<rapidjson::StringBuffer> writer( buffer );
		value.Accept( writer );
		std::string text( buffer.GetString(), buffer.GetSize( ));
		return text.size() > MAX_LENGTH ? text.substr( 0, MAX_LENGTH ) + "..." : text;
	}

	std::string ToText( const rapidjson::Pointer &pointer )
	{
		rapidjson::StringBuffer buffer;
		pointer.Stringify( buffer );
		return buffer.GetSize() ? std::string( buffer.GetString(), buffer.GetSize( )) : "/";
	}

	void FindDuplicateKeys( const rapidjson::Value &value, const std::string &path, std::string_view fileName, config::ErrorList &errors )
	{
		if( value.IsObject( ))
		{
			std::unordered_set<std::string> keys;
			for( const auto &member : value.GetObject( ))
			{
				std::string key( member.name.GetString(), member.name.GetStringLength( ));
				std::string keyPath = path + "/" + key;
				if( !keys.insert( std::move( key )).second )
					errors.Add( fileName, 0, "\"" + keyPath + "\" exists twice, only the first one is used" );
				FindDuplicateKeys( member.value, keyPath, fileName, errors );
			}
		}
		else if( value.IsArray( ))
		{
			for( rapidjson::SizeType i = 0; i < value.Size(); i++ )
				FindDuplicateKeys( value[i], path + "/" + std::to_string( i ), fileName, errors );
		}
	}

	std::string DescribeSchemaError( const rapidjson::Document &document, const rapidjson::SchemaValidator &validator )
	{
		const rapidjson::Pointer position = validator.GetInvalidDocumentPointer();
		const char *keyword = validator.GetInvalidSchemaKeyword();
		std::string text = "\"" + ToText( position ) + "\"";

		if( std::string_view( keyword ) == "additionalProperties" )
			return text + " is unknown";

		if( const rapidjson::Value *value = position.Get( document ))
			text += " = " + ValueToText( *value );
		text += std::string( " does not fit the rule \"" ) + keyword + "\"";

		const auto &error = validator.GetError();
		const auto details = error.FindMember( keyword );
		if( details != error.MemberEnd( ))
			text += ": " + ValueToText( details->value );
		return text;
	}
}

void config::ErrorList::Add( std::string_view fileName, int line, std::string_view message )
{
	std::string text( fileName );
	if( line > 0 )
		text += ":" + std::to_string( line );
	text += ": ";
	text += message;
	Add( std::move( text ));
}

bool config::ParseJson( rapidjson::Document &document, std::string_view text, const char *schemaText, std::string_view fileName, ErrorList &errors )
{
	text = SkipByteOrderMark( text );
	document.Parse<PARSE_FLAGS>( text.data(), text.size( ));
	if( document.HasParseError( ))
	{
		const size_t offset = std::min( document.GetErrorOffset(), text.size( ));
		const int line = 1 + static_cast<int>( std::count( text.begin(), text.begin() + offset, '\n' ));
		errors.Add( fileName, line, rapidjson::GetParseError_En( document.GetParseError( )));
		return false;
	}

	FindDuplicateKeys( document, "", fileName, errors );

	if( !schemaText )
		return true;

	rapidjson::Document schemaDocument;
	schemaDocument.Parse<PARSE_FLAGS>( schemaText );
	if( schemaDocument.HasParseError( ))
	{
		errors.Add( fileName, 0, std::string( "invalid schema in the game code: " ) + rapidjson::GetParseError_En( schemaDocument.GetParseError( )));
		return false;
	}

	const rapidjson::SchemaDocument schema( schemaDocument );
	rapidjson::SchemaValidator validator( schema );
	if( !document.Accept( validator ))
	{
		errors.Add( fileName, 0, DescribeSchemaError( document, validator ));
		return false;
	}
	return true;
}

bool config::ParseKeyValues( std::string_view text, std::string_view fileName, ErrorList &errors, const KeyValueCallback &callback )
{
	bool success = true;
	int line = 0;

	text = SkipByteOrderMark( text );
	while( !text.empty( ))
	{
		const size_t lineEnd = text.find( '\n' );
		std::string_view rest = text.substr( 0, lineEnd );
		text = lineEnd == std::string_view::npos ? std::string_view() : text.substr( lineEnd + 1 );
		line++;

		std::string words[2];
		int count = 0;
		std::string error;
		while( error.empty( ))
		{
			while( !rest.empty() && IsSpace( rest.front( )))
				rest.remove_prefix( 1 );
			if( rest.empty() || rest.substr( 0, 2 ) == "//" )
				break;

			std::string_view word;
			if( rest.front() == '"' )
			{
				const size_t quote = rest.find( '"', 1 );
				if( quote == std::string_view::npos )
				{
					error = "closing quote is missing";
					break;
				}
				word = rest.substr( 1, quote - 1 );
				rest.remove_prefix( quote + 1 );
			}
			else
			{
				size_t length = 0;
				while( length < rest.size() && !IsSpace( rest[length] ) && rest.substr( length, 2 ) != "//" )
					length++;
				word = rest.substr( 0, length );
				rest.remove_prefix( length );
			}

			if( count == 2 )
				error = "more than one value for \"" + words[0] + "\"";
			else
				words[count++] = std::string( word );
		}

		if( error.empty() && count == 0 )
			continue;
		if( error.empty() && count == 1 )
			error = "value for \"" + words[0] + "\" is missing";
		if( error.empty( ))
			error = callback( words[0], words[1] );
		if( !error.empty( ))
		{
			errors.Add( fileName, line, error );
			success = false;
		}
	}
	return success;
}

bool config::ParseInteger( const std::string &text, int &result )
{
	char *end = nullptr;
	errno = 0;
	const long value = std::strtol( text.c_str(), &end, 10 );
	if( text.empty() || *end != '\0' || errno == ERANGE || value < INT_MIN || value > INT_MAX )
		return false;
	result = static_cast<int>( value );
	return true;
}

bool config::ParseBoolean( const std::string &text, bool &result )
{
	std::string lower( text );
	std::transform( lower.begin(), lower.end(), lower.begin(), []( unsigned char c ) { return static_cast<char>( std::tolower( c )); } );

	const bool isTrue = lower == "1" || lower == "true" || lower == "yes" || lower == "on";
	if( !isTrue && lower != "0" && lower != "false" && lower != "no" && lower != "off" )
		return false;
	result = isTrue;
	return true;
}

bool config::ParseRange( const rapidjson::Value &value, float lowest, float highest, float &minimum, float &maximum )
{
	float low = 0.0f, high = 0.0f;
	if( value.IsNumber( ))
		low = high = value.GetFloat();
	else if( value.IsArray( ))
	{
		low = value[0].GetFloat();
		high = value[1].GetFloat();
	}
	else if( value.IsObject( ))
	{
		low = value["min"].GetFloat();
		high = value["max"].GetFloat();
	}
	else
	{
		const std::string text( value.GetString(), value.GetStringLength( ));
		const size_t comma = text.find( ',' );
		if( !ParseNumber( text.substr( 0, comma ), low ))
			return false;
		high = low;
		if( comma != std::string::npos && !ParseNumber( text.substr( comma + 1 ), high ))
			return false;
	}

	if( !( low >= lowest && high <= highest && low <= high ))
		return false;
	minimum = low;
	maximum = high;
	return true;
}

std::string config::WrapJson( const std::string &name, const rapidjson::Value &value )
{
	rapidjson::StringBuffer buffer;
	rapidjson::Writer<rapidjson::StringBuffer> writer( buffer );
	writer.StartObject();
	writer.Key( name.c_str(), (rapidjson::SizeType)name.size( ));
	value.Accept( writer );
	writer.EndObject();
	return std::string( buffer.GetString(), buffer.GetSize( ));
}

bool config::NoCase::operator()( std::string_view a, std::string_view b ) const
{
	return std::lexicographical_compare( a.begin(), a.end(), b.begin(), b.end(), []( char x, char y ) { return ToLower( x ) < ToLower( y ); } );
}

bool config::ParseColor( const rapidjson::Value &value, int ( &color )[3] )
{
	int result[3];
	if( value.IsArray( ))
	{
		for( int i = 0; i < 3; i++ )
			result[i] = value[i].GetInt();
	}
	else if( value.IsInt( ))
	{
		if( value.GetInt() < 0 || value.GetInt() > 0xFFFFFF )
			return false;
		for( int i = 0; i < 3; i++ )
			result[i] = ( value.GetInt() >> ( 16 - i * 8 )) & 0xFF;
	}
	else
	{
		const std::string text( value.GetString(), value.GetStringLength( ));
		int end = 0;
		if( text.size() == 7 && std::sscanf( text.c_str(), "#%2x%2x%2x%n", (unsigned *)&result[0], (unsigned *)&result[1], (unsigned *)&result[2], &end ) == 3 && end == 7 )
			;
		else if( std::sscanf( text.c_str(), "%d %d %d%n", &result[0], &result[1], &result[2], &end ) != 3 || end != (int)text.size( ))
			return false;
	}
	for( int i = 0; i < 3; i++ )
	{
		if( result[i] < 0 || result[i] > 255 )
			return false;
	}
	std::copy( result, result + 3, color );
	return true;
}
