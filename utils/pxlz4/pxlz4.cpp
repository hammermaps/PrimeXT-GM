/*
pxlz4.cpp - packs finished .bsp maps with LZ4 and unpacks them again
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/
#include "lz4container.h"
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

enum class Mode { Pack, Unpack, Test };

static int Usage()
{
	fprintf( stderr,
		"usage: pxlz4 [options] <map.bsp> [more maps]\n"
		"packs maps in place, everything in the file is kept (textures, lighting, appended data)\n\n"
		"    -d        : unpack\n"
		"    -t        : only check packed maps, writes nothing\n"
		"    -o <file> : write the result to another file, for a single map\n" );
	return 2;
}

static bool IsMapName( const std::string &path )
{
	std::string ext = std::filesystem::path( path ).extension().string();
	for( char &c : ext )
		c = char( tolower( (unsigned char)c ));
	return ext == ".bsp";
}

static bool Process( const std::string &path, const std::string &target, Mode mode )
{
	std::vector<uint8_t> in, out;
	std::string error;
	std::error_code ec;

	const auto time = std::filesystem::last_write_time( path, ec );

	if( !Lz4Container::ReadFile( path, in, error ))
	{
		fprintf( stderr, "%s\n", error.c_str() );
		return false;
	}

	const bool packed = Lz4Container::IsContainer( in.data(), in.size() );

	if( mode == Mode::Test && !packed )
	{
		fprintf( stderr, "%s: not packed\n", path.c_str() );
		return false;
	}

	if( packed == ( mode == Mode::Pack ))
	{
		printf( "%s: already %s\n", path.c_str(), packed ? "packed" : "unpacked" );
		if( target == path ) return true;
		out = in;
	}
	else if( mode == Mode::Pack )
	{
		std::vector<uint8_t> check;

		if( !Lz4Container::Pack( in.data(), in.size(), out, error )
			|| !Lz4Container::Unpack( out.data(), out.size(), check, error ))
		{
			fprintf( stderr, "%s: %s\n", path.c_str(), error.c_str() );
			return false;
		}
		if( check != in )
		{
			fprintf( stderr, "%s: the packed map differs from the original, nothing was written\n", path.c_str() );
			return false;
		}
	}
	else if( !Lz4Container::Unpack( in.data(), in.size(), out, error ))
	{
		fprintf( stderr, "%s: %s\n", path.c_str(), error.c_str() );
		return false;
	}

	if( mode == Mode::Test )
	{
		printf( "%s: OK, %zu bytes, %zu unpacked\n", path.c_str(), in.size(), out.size() );
		return true;
	}

	if( !Lz4Container::WriteFile( target, out, error ))
	{
		fprintf( stderr, "%s\n", error.c_str() );
		return false;
	}

	// the compilers compare the file times to find the newest build of a map
	if( !ec ) std::filesystem::last_write_time( target, time, ec );

	printf( "%s: %zu -> %zu bytes (%.0f%%)\n", target.c_str(), in.size(), out.size(),
		in.empty() ? 100.0 : 100.0 * double( out.size() ) / double( in.size() ));
	return true;
}

int main( int argc, char **argv )
{
	std::vector<std::string> files;
	std::string output;
	Mode mode = Mode::Pack;

	for( int i = 1; i < argc; i++ )
	{
		if( !strcmp( argv[i], "-d" )) mode = Mode::Unpack;
		else if( !strcmp( argv[i], "-t" )) mode = Mode::Test;
		else if( !strcmp( argv[i], "-o" ) && i + 1 < argc ) output = argv[++i];
		else if( argv[i][0] == '-' ) return Usage();
		else files.push_back( argv[i] );
	}

	if( files.empty() || ( !output.empty() && files.size() != 1 ))
		return Usage();

	bool valid = true;

	for( const std::string &file : files )
	{
		const std::string &target = output.empty() ? file : output;

		// the engine only unpacks .bsp files
		if( mode == Mode::Pack && !IsMapName( target ))
		{
			fprintf( stderr, "%s: only .bsp maps can be packed, PXWM maps are always compressed\n", target.c_str() );
			valid = false;
		}
		else valid = Process( file, target, mode ) && valid;
	}

	return valid ? 0 : 1;
}
