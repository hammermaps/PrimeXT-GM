/*
warpball_set.h - looks and sounds of teleport effects by name, from a JSON file
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK

The names and the format of the file are those of halflife-featureful.
*/

#pragma once
#include <map>
#include <string>
#include <string_view>
#include "config_file.h"
#include "visual_set.h"

struct warpball_sound_t
{
	std::string	sample;	// empty: no sound
	sound_range_t	volume = 1.0f;
	sound_range_t	pitch = 100.0f;
	float		attenuation = 0.8f;
};

struct warpball_t
{
	warpball_t();	// the usual teleport effect of Half-Life

	warpball_sound_t	sounds[2];
	visual_t		sprites[2];	// no model: no sprite
	visual_t		beam;
	int		beamRadius = 192;
	sound_range_t	beamCount = { 10.0f, 20.0f };
	visual_t		light;	// only with a color and a radius
	struct
	{
		float	radius = 0.0f, duration = 0.0f, frequency = 0.0f, amplitude = 0.0f;
	} shake;
	struct
	{
		int	type = 0;	// bits_SOUND_*
		int	radius = 192;
		float	duration = 0.3f;
	} aiSound;
	float		spawnDelay = 0.0f;
	bool		hasShift = false;	// otherwise the effect is at the center of the monster
	float		verticalShift = 0.0f;	// from its origin
};

class CWarpballSet
{
public:
	void Clear();
	// returns false if nothing of the file can be used
	bool Read( std::string_view text, std::string_view fileName, config::ErrorList &errors );
	// a template or a list of templates by class, nullptr if there is neither
	const warpball_t *Find( std::string_view name, std::string_view className ) const;
	const std::map<std::string, warpball_t> &Templates() const { return m_templates; }

private:
	using Mapping = std::map<std::string, std::string>;
	std::map<std::string, warpball_t>	m_templates;
	std::map<std::string, Mapping>	m_mappings;
};
