/*
hud_notes.cpp - hints about keys, message boxes and the journal

Entities send the names of texts, the texts are in messages.<language>.json or titles.txt.
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "hud.h"
#include "utils.h"
#include "parsemsg.h"
#include "keydefs.h"
#include "hud_notes.h"
#include "hud_config.h"
#include "hud_text.h"
#include "inventory_hud.h"
#include <algorithm>
#include <cctype>
#include <map>

static constexpr float HINT_TIME = 5.0f;
static constexpr float NOTIFICATION_TIME = 4.0f;
static constexpr int WHEEL_LINES = 3;

struct hint_t
{
	std::string	key;
	std::string	text;
	float		time;
};

struct message_box_t
{
	int			id;	// of the entity
	std::string	text;
	int			firstLine;
	std::vector<std::string> lines;
	int			screenWidth;	// the lines were made for this width
};

struct journal_page_t
{
	const journal_section_t *section;
	std::string	record;	// name of the text
	std::string	text;
	std::vector<std::string> lines;
	int			screenWidth;
};

struct notification_t
{
	std::string	text;
	float		time;
};

static CMessageTexts g_texts;
static journal_config_t g_journal;
static std::vector<journal_page_t> g_pages;
static std::vector<notification_t> g_notifications;
static std::vector<message_box_t> g_boxes;
static std::vector<hint_t> g_hints;

static std::string FindText( const std::string &name )
{
	if( const std::string *text = g_texts.Find( name ))
		return *text;
	const client_textmessage_t *title = name.empty() ? nullptr : TextMessageGet( name.c_str( ));
	return title && title->pMessage ? title->pMessage : name;
}

static std::string KeyName( const char *command )
{
	const char *key = gEngfuncs.Key_LookupBinding( command[0] == '+' ? command + 1 : command );	// the engine skips the plus of the binding
	std::string name = key && *key ? key : "UNBOUND";
	std::transform( name.begin(), name.end(), name.begin(), []( unsigned char c ) { return (char)std::toupper( c ); });
	return name;
}

static std::string CommandText( const std::string &command )
{
	static const std::map<std::string, const char *> USUAL =
	{
		{ "+use", "Use" }, { "+jump", "Jump" }, { "+duck", "Duck" }, { "+attack", "Attack" }, { "+attack2", "Second attack" }, { "+reload", "Reload" },
		{ "+forward", "Move forward" }, { "+back", "Move back" }, { "+moveleft", "Move left" }, { "+moveright", "Move right" },
		{ "+speed", "Walk" }, { "+showscores", "Journal" }, { "impulse 100", "Flashlight" }, { "impulse 201", "Spray logo" },
		{ "lastinv", "Last weapon" }, { "save quick", "Quick save" }, { "load quick", "Quick load" },
	};
	if( const std::string *text = g_texts.Find( command ))
		return *text;

	// the key settings of the menu, but "#" marks a name of the menu for a text that is not known here
	std::string file, result;
	config::ErrorList errors;
	if( HudText_ReadFile( "gfx/shell/kb_act.lst", file ))
	{
		config::ParseKeyValues( file, "gfx/shell/kb_act.lst", errors, [&]( const std::string &key, const std::string &value )
		{
			if( key == command && !value.empty() && value[0] != '#' )
				result = value;
			return std::string();
		});
	}
	const auto usual = USUAL.find( command );
	return result.empty() && usual != USUAL.end() ? usual->second : result;
}

static int __MsgFunc_HudHint( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pszName, pbuf, iSize );
	const std::string command = READ_STRING();
	const std::string name = READ_STRING();
	END_READ();

	hint_t hint;
	hint.time = HINT_TIME;
	hint.text = !name.empty() ? FindText( name ) : CommandText( command );
	if( !command.empty( ))
		hint.key = KeyName( command.c_str( ));
	if( hint.text.empty( ))
		hint.text = command;

	const auto it = std::find_if( g_hints.begin(), g_hints.end(), [&]( const hint_t &other ) { return other.key == hint.key && other.text == hint.text; });
	if( it != g_hints.end( ))
		it->time = HINT_TIME;
	else if( !hint.text.empty( ))
		g_hints.push_back( hint );
	return 1;
}

static int __MsgFunc_MessageBox( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pszName, pbuf, iSize );
	const bool open = READ_BYTE() != 0;
	const int id = READ_LONG();
	const std::string name = open ? READ_STRING() : "";
	END_READ();

	g_boxes.erase( std::remove_if( g_boxes.begin(), g_boxes.end(), [id]( const message_box_t &box ) { return box.id == id; }), g_boxes.end( ));
	if( open )
		g_boxes.push_back({ id, FindText( name ), 0, {}, 0 });
	return 1;
}

static int __MsgFunc_Journal( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pszName, pbuf, iSize );
	const bool notify = READ_BYTE() != 0;
	const std::string name = READ_STRING();
	const std::string record = READ_STRING();
	END_READ();

	const auto page = std::find_if( g_pages.begin(), g_pages.end(), [&]( const journal_page_t &p ) { return !Q_stricmp( p.section->name.c_str(), name.c_str( )); });
	if( page == g_pages.end( ))
	{
		gEngfuncs.Con_Printf( "^1Error:^7 journal.json has no section \"%s\"\n", name.c_str( ));
		return 1;
	}

	const journal_section_t &section = *page->section;
	if( notify && !record.empty() && page->record != record )
	{
		std::string text = section.notification.empty() ? "" : FindText( section.notification );
		if( !section.notificationRight.empty( ))
			text += KeyName( "+showscores" ) + FindText( section.notificationRight );
		if( !text.empty( ))
			g_notifications.push_back({ text, NOTIFICATION_TIME });
		if( !section.sound.empty( ))
			gEngfuncs.pfnPlaySoundByName( const_cast<char *>( section.sound.c_str( )), VOL_NORM );
	}
	page->record = record;
	page->text = FindText( record );
	page->screenWidth = 0;
	return 1;
}

static hud_color_t HudColor( const std::optional<hud_color_t> &color )
{
	return color.value_or( hud_color_t{{ gHUD.m_color.r, gHUD.m_color.g, gHUD.m_color.b }} );
}

static void Fill( int x, int y, int width, int height, const hud_color_t &color, int alpha, bool additive )
{
	const auto function = additive ? gEngfuncs.pfnFillRGBA : gEngfuncs.pfnFillRGBABlend;
	function( x, y, width, height, color.rgb[0], color.rgb[1], color.rgb[2], alpha );
}

struct window_t
{
	int	x, y, width, height;	// inside of the padding
	int	Right( void ) const { return x + width; }
	int	Bottom( void ) const { return y + height; }
};

static window_t DrawWindow( bool draw = true )
{
	const int width = (int)( ScreenWidth * g_journal.width ), height = (int)( ScreenHeight * g_journal.height );
	const int x = ( ScreenWidth - width ) / 2, y = ( ScreenHeight - height ) / 2;
	const int paddingX = (int)( width * g_journal.paddingX ), paddingY = (int)( height * g_journal.paddingY );
	if( draw )
	{
		Fill( x, y, width, height, g_journal.background, g_journal.backgroundAlpha, g_journal.backgroundAdditive );
		const hud_color_t frame = HudColor( g_journal.frameColor );
		Fill( x, y, width, 1, frame, g_journal.frameAlpha, g_journal.frameAdditive );
		Fill( x, y + height - 1, width, 1, frame, g_journal.frameAlpha, g_journal.frameAdditive );
		Fill( x, y, 1, height, frame, g_journal.frameAlpha, g_journal.frameAdditive );
		Fill( x + width - 1, y, 1, height, frame, g_journal.frameAlpha, g_journal.frameAdditive );
	}
	return { x + paddingX, y + paddingY, width - paddingX * 2, height - paddingY * 2 };
}

static int RowsPerPage( void )
{
	return std::max( DrawWindow( false ).height / HudText_LineHeight() - 1, 1 );	// the last one tells how to close it
}

static void Scroll( message_box_t &box, int lines )
{
	box.firstLine = std::clamp( box.firstLine + lines, 0, std::max( (int)box.lines.size() - RowsPerPage(), 0 ));
}

static void DrawMessageBox( message_box_t &box )
{
	const window_t window = DrawWindow();
	const hud_color_t color = HudColor( g_journal.textColor );
	const int lineHeight = HudText_LineHeight(), rows = RowsPerPage();
	if( box.screenWidth != ScreenWidth )
	{
		box.lines = HudText_Split( box.text, window.width );
		box.screenWidth = ScreenWidth;
	}
	Scroll( box, 0 );

	const int count = (int)box.lines.size();
	for( int i = 0; i < std::min( rows, count ); i++ )
		HudText_Draw( window.x, window.y + i * lineHeight, box.lines[box.firstLine + i], color.rgb[0], color.rgb[1], color.rgb[2] );

	std::string help = "[" + KeyName( "+use" ) + "]";
	if( count > rows )
		help = std::to_string( box.firstLine + 1 ) + "-" + std::to_string( box.firstLine + rows ) + " / " + std::to_string( count ) + "  " + help;
	HudText_Draw( window.Right() - HudText_Width( help ), window.Bottom() - lineHeight, help, 255, 255, 255 );
}

static void DrawJournal( void )
{
	const window_t window = DrawWindow();
	const hud_color_t color = HudColor( g_journal.textColor );
	const int lineHeight = HudText_LineHeight();
	int y = window.y;

	for( journal_page_t &page : g_pages )
	{
		const int iconHeight = page.section->showInventory ? InventoryHud_JournalHeight() : 0;
		if( page.text.empty() && !iconHeight && !page.section->alwaysShow )
			continue;
		if( page.screenWidth != ScreenWidth )
		{
			page.lines = HudText_Split( page.text, window.width );
			page.screenWidth = ScreenWidth;
		}

		// the inventory is at the bottom if it is the last section
		const int height = lineHeight * ( (int)page.lines.size() + ( page.section->header.empty() ? 0 : 1 )) + iconHeight;
		if( iconHeight && &page == &g_pages.back( ))
			y = std::max( y, window.Bottom() - height );

		if( !page.section->header.empty( ))
		{
			HudText_Draw( window.x, y, FindText( page.section->header ), 255, 255, 255 );
			y += lineHeight;
		}
		for( const std::string &line : page.lines )
		{
			if( y + lineHeight > window.Bottom( ))
				break;
			HudText_Draw( window.x, y, line, color.rgb[0], color.rgb[1], color.rgb[2] );
			y += lineHeight;
		}
		if( iconHeight )
		{
			InventoryHud_DrawJournal( window.x, y );
			y += iconHeight;
		}
		y += lineHeight / 2;
	}
}

static void DrawHints( void )
{
	const hud_color_t color = HudColor( std::nullopt );
	const int lineHeight = HudText_LineHeight(), padding = lineHeight / 2;
	int y = ScreenHeight / 2;

	for( const hint_t &hint : g_hints )
	{
		const std::string key = hint.key.empty() ? "" : "[" + hint.key + "]  ";
		const int keyWidth = HudText_Width( key );
		const int width = keyWidth + HudText_Width( hint.text );
		const int x = ScreenWidth - padding * 3 - width;
		gEngfuncs.pfnFillRGBABlend( x - padding, y - padding, width + padding * 2, lineHeight + padding * 2, 0, 0, 0, 150 );
		HudText_Draw( x, y, key, 255, 255, 255 );
		HudText_Draw( x + keyWidth, y, hint.text, color.rgb[0], color.rgb[1], color.rgb[2] );
		y += lineHeight + padding * 3;
	}
}

static void DrawNotifications( void )
{
	const hud_color_t color = HudColor( g_journal.notificationColor );
	int y = (int)( ScreenHeight * g_journal.notificationY );
	for( const notification_t &notification : g_notifications )
	{
		int r = color.rgb[0], g = color.rgb[1], b = color.rgb[2];
		ScaleColors( r, g, b, (int)( 255 * std::min( notification.time, 1.0f )));
		HudText_Draw( (int)( ScreenWidth * g_journal.notificationX ), y, notification.text, r, g, b );
		y += HudText_LineHeight() * 5 / 4;
	}
}

template<class T> static void RemoveOld( std::vector<T> &list, float timeDelta )
{
	for( T &entry : list )
		entry.time -= timeDelta;
	list.erase( std::remove_if( list.begin(), list.end(), []( const T &entry ) { return entry.time <= 0.0f; }), list.end( ));
}

bool HudNotes_JournalIsOpen( void )
{
	if( !gHUD.m_Scoreboard.m_iShowscoresHeld || gEngfuncs.GetMaxClients() > 1 )
		return false;
	return std::any_of( g_pages.begin(), g_pages.end(), []( const journal_page_t &page )
	{
		return !page.text.empty() || page.section->alwaysShow || ( page.section->showInventory && InventoryHud_JournalHeight( ));
	});
}

void HudNotes_Draw( float timeDelta )
{
	RemoveOld( g_hints, timeDelta );
	RemoveOld( g_notifications, timeDelta );

	if( HudNotes_JournalIsOpen( ))
	{
		g_notifications.clear();
		DrawJournal();
		return;
	}
	InventoryHud_Draw();
	DrawHints();
	DrawNotifications();
	if( !g_boxes.empty( ))
		DrawMessageBox( g_boxes.back( ));
}

static void CloseMessageBox( void )
{
	if( g_boxes.empty( ))
		return;
	const std::string command = "close_messagebox " + std::to_string( g_boxes.back().id ) + "\n";
	gEngfuncs.pfnServerCmd( command.c_str( ));
	g_boxes.pop_back();
}

bool HudNotes_KeyDown( int key, const char *binding )
{
	if( g_boxes.empty() || HudNotes_JournalIsOpen( ))
		return false;

	switch( key )
	{
	case K_MWHEELDOWN: Scroll( g_boxes.back(), WHEEL_LINES ); return true;
	case K_MWHEELUP: Scroll( g_boxes.back(), -WHEEL_LINES ); return true;
	case K_PGDN: Scroll( g_boxes.back(), RowsPerPage( )); return true;
	case K_PGUP: Scroll( g_boxes.back(), -RowsPerPage( )); return true;
	}
	for( const char *command : { "+use", "+attack", "+attack2", "+jump" } )
	{
		if( binding && !Q_stricmp( binding, command ))
		{
			CloseMessageBox();
			return true;
		}
	}
	return false;
}

void HudNotes_Init( void )
{
	HOOK_MESSAGE( HudHint );
	HOOK_MESSAGE( MessageBox );
	HOOK_MESSAGE( Journal );
	gEngfuncs.pfnAddCommand( "messagebox_close", CloseMessageBox );
	InventoryHud_Init();
}

void HudNotes_Reset( void )
{
	g_hints.clear();
	g_boxes.clear();
	g_notifications.clear();
	g_pages.clear();
	for( const journal_section_t &section : g_journal.sections )
		g_pages.push_back({ &section, "", "", {}, 0 });
	InventoryHud_Reset();
}

void HudNotes_VidInit( void )
{
	config::ErrorList errors;
	std::string text;

	// the later ones replace single texts
	g_texts.Clear();
	std::vector<std::string> files = { "messages.en.json", "messages.json" };
	const char *language = gEngfuncs.pfnGetCvarString( "ui_language" );
	if( language && *language )
		files.push_back( std::string( "messages." ) + language + ".json" );
	for( const std::string &file : files )
	{
		if( HudText_ReadFile( file, text ))
			g_texts.Read( text, file, errors, HudText_ReadFile );
	}

	g_journal = journal_config_t();
	if( HudText_ReadFile( "journal.json", text ))
		g_journal.Read( text, "journal.json", errors );
	for( const std::string &message : errors.Messages( ))
		gEngfuncs.Con_Printf( "^1Error:^7 %s\n", message.c_str( ));

	InventoryHud_VidInit();
	HudNotes_Reset();
}
