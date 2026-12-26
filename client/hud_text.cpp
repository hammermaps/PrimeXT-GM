/*
hud_text.cpp - text of the HUD with line breaks
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "hud.h"
#include "utils.h"
#include "hud_text.h"
#include "filesystem_utils.h"
#include <algorithm>

int HudText_Width( const std::string &text )
{
	int width = 0, height = 0;
	GetConsoleStringSize( text.c_str(), &width, &height );
	return width;
}

int HudText_LineHeight( void )
{
	int width = 0, height = 0;
	GetConsoleStringSize( "Ag", &width, &height );
	return std::max( height, 1 );
}

static void SplitParagraph( const std::string &text, int maxWidth, std::vector<std::string> &lines )
{
	lines.emplace_back();
	for( size_t start = 0; start < text.size( ); )
	{
		const size_t end = std::min( text.find( ' ', start ), text.size( ));
		const std::string word = text.substr( start, end - start );
		start = end + 1;
		if( word.empty( ))
			continue;

		std::string &line = lines.back();
		const std::string longer = line.empty() ? word : line + " " + word;
		if( line.empty() || HudText_Width( longer ) <= maxWidth )
			line = longer;
		else
			lines.push_back( word );
	}
}

std::vector<std::string> HudText_Split( const std::string &text, int maxWidth )
{
	std::vector<std::string> lines;
	for( size_t start = 0; start <= text.size( ); )
	{
		const size_t end = std::min( text.find( '\n', start ), text.size( ));
		std::string paragraph = text.substr( start, end - start );
		paragraph.erase( std::remove( paragraph.begin(), paragraph.end(), '\r' ), paragraph.end( ));
		start = end + 1;
		if( end < text.size() || !paragraph.empty( ))	// no empty line after the last line end
			SplitParagraph( paragraph, maxWidth, lines );
	}
	return lines;
}

void HudText_Draw( int x, int y, const std::string &text, int r, int g, int b )
{
	DrawSetTextColor( r / 255.0f, g / 255.0f, b / 255.0f );
	DrawConsoleString( x, y, const_cast<char *>( text.c_str( )));
}

bool HudText_ReadFile( const std::string &path, std::string &text )
{
	std::vector<uint8_t> data;
	if( !fs::FileExists( path ) || !fs::LoadFileToBuffer( path, data ))
		return false;
	text.assign( data.begin(), data.end( ));
	return true;
}
