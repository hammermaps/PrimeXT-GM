// Standalone (rapidjson from vcpkg):
// g++ -std=c++17 -fsanitize=address,undefined -Ibuild/vcpkg_installed/x64-linux/include tests/config_file_test.cpp game_shared/config_file.cpp -o config_file_test && ./config_file_test [cfg and json files]
#include "../game_shared/config_file.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>

namespace
{
	const char *SCHEMA = R"({
		"type": "object",
		"properties": { "volume": { "type": "number", "minimum": 0, "maximum": 1 }, "list": { "type": "array" } },
		"additionalProperties": false
	})";

	bool Json( const char *text, std::string &error, const char *schema = SCHEMA )
	{
		rapidjson::Document document;
		config::ErrorList errors;
		const bool success = config::ParseJson( document, text, schema, "a.json", errors );
		error = errors.Empty() ? "" : errors.Messages().front();
		return success;
	}

	void TestJson()
	{
		std::string error;
		assert( Json( "\xEF\xBB\xBF{ \"volume\": 0.5, /* comment */ \"list\": [1, 2,], }", error ) && error.empty( ));
		assert( !Json( "{\n\"volume\": 0.5\n\"list\": []\n}", error ) && error.rfind( "a.json:3: ", 0 ) == 0 );
		assert( !Json( "", error ) && !error.empty( ));
		assert( !Json( "{ \"volume\": 2 }", error ) && error.find( "\"/volume\" = 2" ) != std::string::npos && error.find( "maximum" ) != std::string::npos );
		assert( !Json( "{ \"volumee\": 1 }", error ) && error.find( "\"/volumee\" is unknown" ) != std::string::npos );
		assert( Json( "{ \"volume\": 1, \"volume\": 0 }", error ) && error.find( "exists twice" ) != std::string::npos );
		assert( Json( "{ \"any\": 1 }", error, nullptr ) && error.empty( ));
		assert( !Json( "{}", error, "{ broken" ) && error.find( "schema" ) != std::string::npos );
	}

	void TestKeyValues()
	{
		std::map<std::string, std::string> pairs;
		config::ErrorList errors;
		auto store = [&]( const std::string &key, const std::string &value ) -> std::string
		{
			if( key == "bad" )
				return "refused";
			pairs[key] = value;
			return "";
		};

		assert( config::ParseKeyValues( "// text\r\n\r\na 1\r\n  b\t\"two words\" // c\nc 3//d\nurl \"a//b\"\nlast 5", "f.cfg", errors, store ));
		assert( errors.Empty() && pairs.size() == 5 );
		assert( pairs["a"] == "1" && pairs["b"] == "two words" && pairs["c"] == "3" && pairs["url"] == "a//b" && pairs["last"] == "5" );

		pairs.clear();
		assert( !config::ParseKeyValues( "a\nb 1 2\nc \"open\nbad 1\ngood 1\n", "f.cfg", errors, store ));
		assert( errors.Messages().size() == 4 && pairs.size() == 1 && pairs["good"] == "1" );
		assert( errors.Messages()[3] == "f.cfg:4: refused" );
	}

	void TestValues()
	{
		int number = 7;
		bool flag = false;
		assert( config::ParseInteger( "-12", number ) && number == -12 );
		assert( !config::ParseInteger( "", number ) && !config::ParseInteger( "1x", number ) && !config::ParseInteger( "99999999999999", number ) && number == -12 );
		assert( config::ParseBoolean( "Yes", flag ) && flag && config::ParseBoolean( "off", flag ) && !flag );
		assert( !config::ParseBoolean( "2", flag ) && !config::ParseBoolean( "", flag ));
	}
}

int main( int argc, char **argv )
{
	TestJson();
	TestKeyValues();
	TestValues();

	// real files, to compare the syntax with other projects
	bool success = true;
	for( int i = 1; i < argc; ++i )
	{
		const std::string name = argv[i];
		std::ifstream file( name, std::ios::binary );
		const std::string text(( std::istreambuf_iterator<char>( file )), std::istreambuf_iterator<char>( ));
		config::ErrorList errors;
		rapidjson::Document document;
		if( name.size() > 5 && name.substr( name.size() - 5 ) == ".json" )
			success &= config::ParseJson( document, text, nullptr, name, errors );
		else
			success &= config::ParseKeyValues( text, name, errors, []( const std::string &, const std::string & ) { return std::string(); } );
		for( const std::string &message : errors.Messages( ))
			std::cout << message << '\n';
	}
	std::cout << ( success ? "config_file_test: ok\n" : "config_file_test: errors in the given files\n" );
	return success ? 0 : 1;
}
