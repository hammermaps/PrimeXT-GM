/*
lz4container.h - packing of files into PXLZ containers
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// The layout is described in common/lz4_container.h
namespace Lz4Container
{
	bool IsContainer( const void *data, size_t size );
	bool Pack( const void *data, size_t size, std::vector<uint8_t> &out, std::string &error );
	bool Unpack( const void *data, size_t size, std::vector<uint8_t> &out, std::string &error );

	bool ReadFile( const std::string &path, std::vector<uint8_t> &out, std::string &error );
	// writes a temporary file first, a failure never damages an existing file
	bool WriteFile( const std::string &path, const std::vector<uint8_t> &data, std::string &error );
}
