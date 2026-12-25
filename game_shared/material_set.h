/*
material_set.h - physical materials: sounds, decals and particles of a surface, read from text and JSON files
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once
#include "config_file.h"
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

struct physical_material_t
{
	std::string	name;
	std::string	types;		// letters of sound/materials.txt, may be empty
	std::string	decal;
	std::vector<std::string> parts;
	std::vector<std::string> impactSounds;
	std::vector<std::string> stepSounds;	// right and left foot take turns
	float		stepVolume[2] = { 0.2f, 0.5f };	// walking, running
	int			stepTime[2] = { 400, 300 };	// msec between two steps
	float		impactVolume = 1.0f;
	float		crowbarVolume = 0.2f;	// how loud the crowbar itself is on this surface
	float		impactAttenuation = 1.0f;
	bool		impactSparks = false;
};

// Sources, later ones win:
//  built-in materials, scripts/materials.def, features/materials.json (format of halflife-featureful)
//  sound/materials.txt assigns textures to materials by a letter
class CMaterialSet
{
public:
	using SoundFilter = std::function<bool( const std::string &sound )>;	// false: the file does not exist

	static constexpr size_t MAX_SOUNDS = 16;	// per list

	explicit CMaterialSet( SoundFilter soundExists = nullptr );

	bool ReadDefinitions( std::string_view text, std::string_view fileName, config::ErrorList &errors );
	bool ReadJson( std::string_view text, std::string_view fileName, config::ErrorList &errors );
	void ReadTextureTypes( std::string_view text );
	void Finish();	// after all files: materials without sounds take those of the default material

	const std::vector<physical_material_t> &Materials() const { return m_materials; }
	int Find( std::string_view name ) const;		// index or -1
	int FindType( char type ) const;				// index or -1
	int FindTexture( std::string_view textureName ) const;	// index or -1, ignores prefixes like "+0" and "{"
	int DefaultMaterial() const { return m_default; }
	size_t TextureCount() const { return m_textures.size(); }

private:
	bool ReadBlocks( std::string_view text, std::string_view fileName, config::ErrorList &errors );
	physical_material_t &Get( const std::string &name );
	void SetTypes( physical_material_t &material, const std::string &types );
	void SetSounds( std::vector<std::string> &target, const std::vector<std::string> &sounds ) const;

	SoundFilter m_soundExists;
	std::vector<physical_material_t> m_materials;
	std::unordered_map<std::string, char> m_textures;
	int m_default = 0;
	int m_defaultStep = -1;
};
