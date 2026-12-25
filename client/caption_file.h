/*
caption_file.h - subtitles of sentences and sounds, read from text files (format of halflife-featureful)
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once
#include "../game_shared/config_file.h"
#include <string>
#include <string_view>
#include <unordered_map>

struct caption_color_t
{
	int r = 255, g = 255, b = 255;
};

struct caption_t
{
	std::string		text;	// UTF-8
	caption_color_t	color;
	float			duration = 0.0f;	// seconds
	float			delay = 0.0f;
};

class CCaptionFile
{
public:
	void Clear();
	void ReadProfiles( std::string_view text, std::string_view fileName, config::ErrorList &errors );	// "sc 225 225 225"
	void ReadCaptions( std::string_view text, std::string_view fileName, config::ErrorList &errors );	// "NAME !duration ^delay sc Text", replaces older ones
	const caption_t *Find( std::string_view name ) const;	// ignores the case
	size_t Count() const { return m_captions.size(); }

private:
	std::unordered_map<std::string, caption_color_t> m_profiles;
	std::unordered_map<std::string, caption_t> m_captions;
};
