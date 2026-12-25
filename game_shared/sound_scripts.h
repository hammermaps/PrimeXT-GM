/*
sound_scripts.h - named sounds with channel, volume, range and pitch, changeable by a JSON file
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later

The names and the format of the file are those of halflife-featureful.
*/

#pragma once
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>
#include "config_file.h"

struct sound_range_t
{
	sound_range_t( float value ) : min( value ), max( value ) {}
	sound_range_t( float low, float high ) : min( low ), max( high ) {}

	float	min, max;
};

struct sound_script_t
{
	std::vector<std::string>	waves;		// one is picked at random; without '/' and '.' it is a group of sentences
	int			channel = 0;		// CHAN_*
	sound_range_t		volume = 1.0f;
	float			attenuation = 0.8f;	// ATTN_NORM
	sound_range_t		pitch = 100.0f;
};

// The sound the code plays when the file says nothing else.
struct sound_script_default_t
{
	const char		*name;
	int			channel;
	std::vector<const char *>	waves;
	sound_range_t		pitch = 100.0f;
	sound_range_t		volume = 1.0f;
	float			attenuation = 0.8f;
};

// Changes for a single call, for example the voice of an entity. They also apply to values of the file.
struct sound_modifier_t
{
	float	volumeScale = 1.0f;
	float	pitchScale = 1.0f;
	float	pitchShift = 0.0f;
	int	avoidWave = -1;		// index that EmitSoundScript returned before, to not play the same wave twice
	int	flags = 0;		// SND_CHANGE_PITCH and so on, to change a loop that is already playing. Takes the first wave
	const char *wave = nullptr;	// chosen by the map instead of those of the script
};

// a number or "norm", "idle", "static", "none"; false if the name is unknown
bool ReadAttenuation( const rapidjson::Value &value, float &attenuation );

class CSoundScripts
{
public:
	void Clear();
	// Returns false if the file cannot be used. Single wrong scripts are reported and left out.
	bool Read( std::string_view text, std::string_view fileName, config::ErrorList &errors );

	// Makes the script known. Values that the file sets are kept. The pointer stays valid until Clear.
	const sound_script_t *Define( const sound_script_default_t &standard );
	// The same sound under another name, so that the file can change it for one kind of entity:
	// what the file sets for the base also applies to the derived script.
	const sound_script_t *Define( const char *name, const sound_script_default_t &base );
	// for a replacement that only one kind of entity uses
	const sound_script_t *DefineCopy( std::string_view name, const sound_script_t &base );
	// only scripts that are defined
	const sound_script_t *Find( std::string_view name ) const;

	using Visitor = std::function<void( const std::string &name, const sound_script_t &script, bool fromFile, bool used )>;
	void ForEach( const Visitor &visitor ) const;

	static const char *ChannelName( int channel );

private:
	struct Entry
	{
		sound_script_t	script;
		bool		fromFile = false;
		bool		defined = false;
		bool		hasWaves = false, hasChannel = false, hasVolume = false, hasAttenuation = false, hasPitch = false;
	};

	const sound_script_t *Complete( std::string_view name, const sound_script_t &standard );

	std::map<std::string, Entry, config::NoCase> m_scripts;
};
