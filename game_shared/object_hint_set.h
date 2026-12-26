/*
object_hint_set.h - which entities are marked for the player, read from a JSON file

The names and the format of the file are those of halflife-featureful.
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#pragma once
#include <map>
#include <string>
#include <string_view>
#include "config_file.h"

struct hint_visual_t
{
	std::string	sprite;
	int			color[3] = { 0, 0, 0 };	// black: the one of the HUD
	float		scale = 1.0f;

	bool operator==( const hint_visual_t &other ) const;
};

// empty sprites are not shown
struct hint_visuals_t
{
	hint_visual_t	normal, unusable, locked;
	bool Any( void ) const { return !normal.sprite.empty() || !unusable.sprite.empty() || !locked.sprite.empty(); }
};

struct object_hint_t
{
	hint_visuals_t	scan;			// all near entities
	hint_visuals_t	interaction;	// the one that the use key reaches
	float		distance = 0.0f;	// for scan, 0: as far as the use key
	float		verticalOffset = 0.0f;
};

class CObjectHintSet
{
public:
	void Clear( void ) { *this = CObjectHintSet(); }
	bool Read( std::string_view text, std::string_view fileName, config::ErrorList &errors );
	bool Empty( void ) const { return m_hints.empty(); }
	float MaxDistance( void ) const { return m_maxDistance; }

	const object_hint_t *Find( std::string_view name ) const;
	const object_hint_t *ForClass( std::string_view className ) const { return FindIn( m_classes, className ); }
	const object_hint_t *ForItem( std::string_view itemName ) const { return FindIn( m_items, itemName ); }
	const object_hint_t *ForCategory( std::string_view category ) const { return FindIn( m_categories, category ); }	// "ammo", "weapon"

private:
	using NameMap = std::map<std::string, std::string, config::NoCase>;
	const object_hint_t *FindIn( const NameMap &names, std::string_view name ) const;

	std::map<std::string, object_hint_t, config::NoCase> m_hints;
	NameMap	m_classes, m_items, m_categories;
	float	m_maxDistance = 0.0f;
};
