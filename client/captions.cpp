/*
captions.cpp - subtitles of spoken sentences
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later

The server sends the name of every sentence that a player can hear (UTIL_ShowCaption),
only names with an entry in sound/captions.txt are shown.
*/

#include "hud.h"
#include "utils.h"
#include "parsemsg.h"
#include "captions.h"
#include "caption_file.h"
#include "filesystem_utils.h"
#include <algorithm>
#include <string>
#include <vector>

static constexpr size_t MAX_SHOWN = 5;

struct shown_caption_t
{
	std::string	name;
	caption_t	caption;
	float		delay, time;	// remaining seconds
	std::vector<std::string> lines;
	int			screenWidth;	// the lines were made for this width
};

static cvar_t *cl_subtitles;
static CCaptionFile g_captions;
static std::vector<shown_caption_t> g_shown;

static bool ReadTextFile( const std::string &path, std::string &text )
{
	std::vector<uint8_t> data;
	if( !fs::FileExists( path ) || !fs::LoadFileToBuffer( path, data ))
		return false;
	text.assign( data.begin(), data.end( ));
	return true;
}

static void LoadCaptions( void )
{
	config::ErrorList errors;
	std::string text;

	g_captions.Clear();
	if( ReadTextFile( "sound/captions_profiles.txt", text ))
		g_captions.ReadProfiles( text, "sound/captions_profiles.txt", errors );
	if( ReadTextFile( "sound/captions.txt", text ))
		g_captions.ReadCaptions( text, "sound/captions.txt", errors );

	// a translation may contain only a part of the captions
	const char *language = gEngfuncs.pfnGetCvarString( "ui_language" );
	if( language && *language )
	{
		const std::string path = std::string( "sound/captions_" ) + language + ".txt";
		if( ReadTextFile( path, text ))
			g_captions.ReadCaptions( text, path, errors );
	}

	for( const std::string &message : errors.Messages( ))
		gEngfuncs.Con_Printf( "^1Error:^7 %s\n", message.c_str( ));
}

static float ReadingTime( const std::string &text )
{
	const auto letters = std::count_if( text.begin(), text.end(), []( char c ) { return ( c & 0xC0 ) != 0x80; });
	return 2.0f + letters / 16.0f;
}

static int __MsgFunc_Caption( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pszName, pbuf, iSize );
	const std::string name = READ_STRING();
	END_READ();

	const caption_t *caption = g_captions.Find( name );
	if( !caption )
		return 1;

	// the same sound again: start from the beginning
	g_shown.erase( std::remove_if( g_shown.begin(), g_shown.end(), [&]( const shown_caption_t &shown ) { return shown.name == name; }), g_shown.end( ));
	if( g_shown.size() >= MAX_SHOWN )
		g_shown.erase( g_shown.begin( ));

	g_shown.push_back({ name, *caption, caption->delay, caption->duration > 0.0f ? caption->duration : ReadingTime( caption->text ), {}, 0 });
	return 1;
}

static int TextWidth( const std::string &text )
{
	int width = 0, height = 0;
	GetConsoleStringSize( text.c_str(), &width, &height );
	return width;
}

static std::vector<std::string> SplitLines( const std::string &text, int maxWidth )
{
	std::vector<std::string> lines( 1 );
	for( size_t start = 0; start < text.size( ); )
	{
		const size_t end = std::min( text.find( ' ', start ), text.size( ));
		const std::string word = text.substr( start, end - start );
		start = end + 1;
		if( word.empty( ))
			continue;

		std::string &line = lines.back();
		const std::string longer = line.empty() ? word : line + " " + word;
		if( line.empty() || TextWidth( longer ) <= maxWidth )
			line = longer;
		else
			lines.push_back( word );
	}
	return lines;
}

void Captions_Init( void )
{
	cl_subtitles = CVAR_REGISTER( "cl_subtitles", "1", FCVAR_ARCHIVE );
	HOOK_MESSAGE( Caption );
}

void Captions_VidInit( void )
{
	g_shown.clear();
	LoadCaptions();
}

void Captions_Draw( float timeDelta )
{
	for( shown_caption_t &shown : g_shown )
		( shown.delay > 0.0f ? shown.delay : shown.time ) -= timeDelta;
	g_shown.erase( std::remove_if( g_shown.begin(), g_shown.end(), []( const shown_caption_t &shown ) { return shown.time <= 0.0f; }), g_shown.end( ));

	if( g_shown.empty() || cl_subtitles->value == 0.0f )
		return;

	int unused = 0, lineHeight = 0;
	GetConsoleStringSize( "Ag", &unused, &lineHeight );
	const int border = std::max( lineHeight / 2, 2 );
	const int maxWidth = std::min( ScreenWidth * 8 / 10, lineHeight * 40 );

	int lineCount = 0, width = 0, blocks = 0;
	for( shown_caption_t &shown : g_shown )
	{
		if( shown.delay > 0.0f )
			continue;
		if( shown.screenWidth != ScreenWidth )
		{
			shown.lines = SplitLines( shown.caption.text, maxWidth );
			shown.screenWidth = ScreenWidth;
		}
		for( const std::string &line : shown.lines )
			width = std::max( width, TextWidth( line ));
		lineCount += (int)shown.lines.size();
		blocks++;
	}
	if( !blocks )
		return;

	// above the numbers of the HUD
	const int gap = lineHeight / 4;
	const int height = lineCount * lineHeight + ( blocks - 1 ) * gap;
	const int x = ( ScreenWidth - width ) / 2;
	int y = ScreenHeight - ScreenHeight / 8 - height;
	gEngfuncs.pfnFillRGBABlend( x - border, y - border, width + border * 2, height + border * 2, 0, 0, 0, 150 );

	for( const shown_caption_t &shown : g_shown )
	{
		if( shown.delay > 0.0f )
			continue;
		for( const std::string &line : shown.lines )
		{
			DrawSetTextColor( shown.caption.color.r / 255.0f, shown.caption.color.g / 255.0f, shown.caption.color.b / 255.0f );
			DrawConsoleString( x, y, (char *)line.c_str( ));
			y += lineHeight;
		}
		y += gap;
	}
}
