/*
effect_light_set.h - which sprites, models and beams give light, read from a JSON file
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once
#include <map>
#include <string>
#include <string_view>
#include <vector>

struct effect_light_t
{
	float	radius = 0.0f;		// at a scale of 1, grows with its root
	float	brightness = 1.0f;
	float	flicker = 0.0f;		// 0 - 1
	bool	shadows = false;
	bool	blast = false;		// explosion: flash, shock wave and smoke
	bool	hasColor = false;	// otherwise the color of the sprite
	float	color[3] = { 1.0f, 1.0f, 1.0f };
};

// color of a sprite as a light and how much of it every frame gives
struct sprite_light_t
{
	float	color[3] = { 1.0f, 1.0f, 1.0f };	// the largest is 1
	std::vector<float> frames;	// 0 - 1
};

class CEffectLightSet
{
public:
	using LightMap = std::map<std::string, effect_light_t, std::less<>>;	// lower case names of the files

	void Clear( void ) { m_entities.clear(); m_beams.clear(); }
	bool Read( std::string_view text, std::string_view fileName, std::vector<std::string> &errors );
	const effect_light_t *ForEntity( std::string_view model ) const { return Find( m_entities, model ); }
	const effect_light_t *ForBeam( std::string_view sprite ) const { return Find( m_beams, sprite ); }

private:
	static const effect_light_t *Find( const LightMap &lights, std::string_view name );
	LightMap	m_entities, m_beams;
};

// data: a file in the IDSP format, version 2. Returns false if it is none.
bool MeasureSpriteLight( const unsigned char *data, size_t size, sprite_light_t &result );
