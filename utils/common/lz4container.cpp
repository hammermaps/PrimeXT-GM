/*
lz4container.cpp - packing of files into PXLZ containers
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/
#include "lz4container.h"
#include "lz4_container.h"
#include <lz4hc.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <filesystem>

namespace Lz4Container
{

static void Write32( uint8_t *out, uint32_t value )
{
	for( int i = 0; i < 4; i++ )
		out[i] = uint8_t( value >> ( i * 8 ));
}

static uint32_t Crc32( const uint8_t *data, size_t size )
{
	static const std::array<uint32_t, 256> table = []
	{
		std::array<uint32_t, 256> t{};
		for( uint32_t i = 0; i < 256; i++ )
		{
			t[i] = i;
			for( int bit = 0; bit < 8; bit++ )
				t[i] = ( t[i] >> 1 ) ^ ( t[i] & 1 ? 0xEDB88320u : 0 );
		}
		return t;
	}();

	uint32_t crc = 0xFFFFFFFFu;
	for( size_t i = 0; i < size; i++ )
		crc = table[( crc ^ data[i] ) & 0xFF] ^ ( crc >> 8 );
	return crc ^ 0xFFFFFFFFu;
}

bool IsContainer( const void *data, size_t size )
{
	return PXLZ_IsContainer( data, size );
}

bool Pack( const void *data, size_t size, std::vector<uint8_t> &out, std::string &error )
{
	const uint8_t *in = static_cast<const uint8_t *>( data );

	if( size > PXLZ_MAX_FILE_SIZE )
	{
		error = "files over 2 GB are not supported";
		return false;
	}

	const uint32_t blocks = uint32_t(( size + PXLZ_BLOCK_SIZE - 1 ) / PXLZ_BLOCK_SIZE );
	const size_t table = PXLZ_HEADER_SIZE;
	std::vector<char> packed( LZ4_compressBound( PXLZ_BLOCK_SIZE ));

	out.assign( table + size_t( blocks ) * 4, 0 );

	for( uint32_t i = 0; i < blocks; i++ )
	{
		const uint8_t *block = in + size_t( i ) * PXLZ_BLOCK_SIZE;
		const int length = int( std::min<size_t>( PXLZ_BLOCK_SIZE, size - size_t( i ) * PXLZ_BLOCK_SIZE ));
		const int result = LZ4_compress_HC( reinterpret_cast<const char *>( block ), packed.data(), length, int( packed.size()), LZ4HC_CLEVEL_MAX );
		const bool raw = ( result <= 0 || result >= length );

		Write32( &out[table + size_t( i ) * 4], uint32_t( raw ? length : result ));
		if( raw ) out.insert( out.end(), block, block + length );
		else out.insert( out.end(), packed.begin(), packed.begin() + result );
	}

	if( out.size() > PXLZ_MAX_FILE_SIZE )
	{
		error = "files over 2 GB are not supported";
		return false;
	}

	memcpy( out.data(), PXLZ_IDENT, 4 );
	Write32( &out[4], PXLZ_VERSION | ( uint32_t( PXLZ_HEADER_SIZE ) << 16 ));
	Write32( &out[8], PXLZ_BLOCK_SIZE );
	Write32( &out[12], blocks );
	Write32( &out[16], uint32_t( size ));
	Write32( &out[24], Crc32( in, size ));
	Write32( &out[28], Crc32( out.data() + table, size_t( blocks ) * 4 ));
	return true;
}

bool Unpack( const void *data, size_t size, std::vector<uint8_t> &out, std::string &error )
{
	const uint8_t *in = static_cast<const uint8_t *>( data );
	pxlz_header_t hdr;

	if( !PXLZ_ParseHeader( in, size, &hdr ) || hdr.block_count > ( size - PXLZ_HEADER_SIZE ) / 4 )
	{
		error = "damaged or unsupported LZ4 header";
		return false;
	}

	const uint8_t *table = in + PXLZ_HEADER_SIZE;
	size_t pos = PXLZ_HEADER_SIZE + size_t( hdr.block_count ) * 4;

	if( Crc32( table, size_t( hdr.block_count ) * 4 ) != hdr.table_crc32 )
	{
		error = "damaged LZ4 block table";
		return false;
	}

	out.resize( hdr.size );

	for( uint32_t i = 0; i < hdr.block_count; i++ )
	{
		const uint32_t stored = PXLZ_Read32( table + size_t( i ) * 4 );
		const uint32_t length = PXLZ_BlockLength( &hdr, i );
		uint8_t *block = out.data() + size_t( i ) * hdr.block_size;

		if( stored == 0 || stored > length || stored > size - pos )
		{
			error = "damaged LZ4 block table";
			return false;
		}

		if( stored == length )
			memcpy( block, in + pos, length );
		else if( !LZ4_BlockDecode( in + pos, stored, block, length ))
		{
			error = "damaged LZ4 block";
			return false;
		}
		pos += stored;
	}

	if( pos != size || Crc32( out.data(), out.size()) != hdr.crc32 )
	{
		error = "the unpacked data does not match its checksum";
		return false;
	}

	return true;
}

bool ReadFile( const std::string &path, std::vector<uint8_t> &out, std::string &error )
{
	std::error_code ec;
	const auto size = std::filesystem::file_size( path, ec );
	FILE *f = ec ? nullptr : fopen( path.c_str(), "rb" );

	if( !f )
	{
		error = "can't open " + path;
		return false;
	}

	out.resize( size_t( size ));
	const bool valid = out.empty() || fread( out.data(), 1, out.size(), f ) == out.size();
	fclose( f );

	if( !valid ) error = "can't read " + path;
	return valid;
}

bool WriteFile( const std::string &path, const std::vector<uint8_t> &data, std::string &error )
{
	const std::string temp = path + ".tmp";
	std::error_code ec;
	FILE *f = fopen( temp.c_str(), "wb" );

	if( !f )
	{
		error = "can't write " + temp;
		return false;
	}

	bool valid = data.empty() || fwrite( data.data(), 1, data.size(), f ) == data.size();
	valid = ( fclose( f ) == 0 ) && valid;

	if( valid )
	{
		std::filesystem::rename( temp, path, ec );
		valid = !ec;
	}

	if( !valid )
	{
		std::filesystem::remove( temp, ec );
		error = "can't write " + path;
	}

	return valid;
}

}
