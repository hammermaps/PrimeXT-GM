/*
inventory_hud.cpp - display of the things that the player carries

Every item can have an icon of sprites/hud.txt and a place on the screen in sprites/hud_inventory.json.
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "hud.h"
#include "utils.h"
#include "parsemsg.h"
#include "ammohistory.h"
#include "inventory_hud.h"
#include "hud_config.h"
#include "hud_text.h"
#include "fx_flags.h"
#include <algorithm>
#include <vector>

struct carried_item_t
{
	std::string	name;
	int			count;
	const inventory_look_t *look;
	SpriteHandle	sprite;
	wrect_t		rect;

	int Width( void ) const { return rect.right - rect.left; }
	int Height( void ) const { return rect.bottom - rect.top; }
	bool ShowsCount( void ) const { return count > 1 || look->showCountWhenOne; }
	std::string CountText( void ) const { return ShowsCount() ? "x" + std::to_string( count ) : std::string(); }
	int FullWidth( void ) const { return Width() + ( ShowsCount() ? HudText_Width( CountText( )) : 0 ); }
};

static constexpr int GAP = 5;

static CInventoryLooks g_looks;
static std::vector<carried_item_t> g_items;

static int __MsgFunc_Inventory( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pszName, pbuf, iSize );
	const int flags = READ_BYTE();
	const int count = READ_SHORT();
	const std::string name = READ_STRING();
	END_READ();

	const auto it = std::find_if( g_items.begin(), g_items.end(), [&]( const carried_item_t &item ) { return item.name == name; });
	if( count <= 0 )
	{
		if( it != g_items.end( ))
			g_items.erase( it );
		return 1;
	}

	// an item without a look or an icon is only there for the logic of the map
	const inventory_look_t *look = g_looks.Find( name );
	const int sprite = look ? gHUD.GetSpriteIndex( look->sprite.c_str( )) : -1;
	if( sprite < 0 )
		return 1;

	if( it != g_items.end( ))
		it->count = count;
	else
		g_items.push_back({ name, count, look, gHUD.GetSprite( sprite ), gHUD.GetSpriteRect( sprite ) });
	if( FBitSet( flags, INVENTORY_SHOW_IN_HISTORY ) && look->showInHistory )
		gHR.AddToHistory( HISTSLOT_ITEM, look->sprite.c_str( ));
	return 1;
}

static void DrawItem( const carried_item_t &item, int x, int y )
{
	int r = gHUD.m_color.r, g = gHUD.m_color.g, b = gHUD.m_color.b;
	if( item.look->color )
	{
		r = item.look->color->rgb[0];
		g = item.look->color->rgb[1];
		b = item.look->color->rgb[2];
	}

	if( item.ShowsCount( ))
	{
		// brighter than the icon, a dark blue would be unreadable
		int textR = ( r + 255 ) / 2, textG = ( g + 255 ) / 2, textB = ( b + 255 ) / 2;
		ScaleColors( textR, textG, textB, g_looks.TextAlpha( ));
		HudText_Draw( x + item.Width(), y + std::max( item.Height() - HudText_LineHeight(), 0 ), item.CountText(), textR, textG, textB );
	}
	ScaleColors( r, g, b, item.look->alpha ? item.look->alpha : g_looks.SpriteAlpha( ));
	SPR_Set( item.sprite, r, g, b );
	SPR_DrawAdditive( 0, x, y, &item.rect );
}

void InventoryHud_Draw( void )
{
	int bottomWidth = -GAP;
	for( const carried_item_t &item : g_items )
	{
		if( item.look->place == inventory_place_t::Bottom )
			bottomWidth += item.FullWidth() + GAP;
	}

	int xBottom = ( ScreenWidth - bottomWidth ) / 2;
	int yLeft = ScreenHeight / 6, yRight = yLeft;
	for( const carried_item_t &item : g_items )
	{
		const int step = std::max( item.Height(), item.ShowsCount() ? HudText_LineHeight() : 0 ) + GAP;
		switch( item.look->place )
		{
		case inventory_place_t::TopLeft:
			DrawItem( item, GAP, yLeft );
			yLeft += step;
			break;
		case inventory_place_t::TopRight:
			DrawItem( item, ScreenWidth - GAP - item.FullWidth(), yRight );
			yRight += step;
			break;
		case inventory_place_t::Bottom:
			DrawItem( item, xBottom, ScreenHeight - GAP - item.Height( ));
			xBottom += item.FullWidth() + GAP;
			break;
		case inventory_place_t::Hide:
			break;
		}
	}
}

int InventoryHud_JournalHeight( void )
{
	int height = 0;
	for( const carried_item_t &item : g_items )
	{
		if( item.look->showInJournal )
			height = std::max( { height, item.Height(), HudText_LineHeight() } );
	}
	return height;
}

void InventoryHud_DrawJournal( int x, int y )
{
	for( const carried_item_t &item : g_items )
	{
		if( !item.look->showInJournal )
			continue;
		DrawItem( item, x, y );
		x += item.FullWidth() + GAP;
	}
}

void InventoryHud_Init( void )
{
	HOOK_MESSAGE( Inventory );
}

void InventoryHud_VidInit( void )
{
	static const char *FILE_NAME = "sprites/hud_inventory.json";
	config::ErrorList errors;
	std::string text;

	g_items.clear();
	g_looks.Clear();
	if( HudText_ReadFile( FILE_NAME, text ))
		g_looks.Read( text, FILE_NAME, errors );
	for( const std::string &message : errors.Messages( ))
		gEngfuncs.Con_Printf( "^1Error:^7 %s\n", message.c_str( ));
}

void InventoryHud_Reset( void )
{
	g_items.clear();
}
