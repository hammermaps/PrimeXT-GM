/*
material.h - material description for both client and server
Copyright (C) 2015 Uncle Mike

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/

#pragma once
#ifndef MATERIAL_H
#define MATERIAL_H

#include "com_model.h"
#include "vector.h"
#include <string>
#include <vector>

#define MAX_MAT_SOUNDS		16
#define DEFAULT_SMOOTHNESS	0.0f

struct matdef_t
{
	char		name[32];	// material name
	const char	*impact_decal;
	const char	*impact_parts[MAX_MAT_SOUNDS+1];	// for terminator
	const char	*impact_sounds[MAX_MAT_SOUNDS+1];
	const char	*step_sounds[MAX_MAT_SOUNDS+1];	// right and left foot take turns
	int			num_impact_sounds;
	int			num_step_sounds;
	float		step_volume[2];		// walking, running
	int			step_time[2];		// msec between two steps
	float		impact_volume;
	float		impact_attenuation;
	float		crowbar_volume;		// how loud the crowbar itself is on this surface
	bool		impact_sparks;
	char		types[8];			// letters in sound/materials.txt
};

// materials that the game needs itself, they always exist
enum matdef_builtin_e
{
	MATDEF_SLOSH = 0,
	MATDEF_WADE,
	MATDEF_LADDER,
	MATDEF_FLESH,
	MATDEF_BUILTIN_COUNT
};

// NOTE: if this is changed it must be changed in studio.h and com_model.h too!!!
struct matdesc_t
{
	float		smoothness;			// smoothness factor
	vec2_t		detailScale;		// detail texture scales x, y
	float		reflectScale;		// reflection scale for translucent water
	float		refractScale;		// refraction scale for mirrors, windows, water
	float		aberrationScale;	// chromatic abberation
	float		reliefScale;		// relief-mapping
	float       swayHeight;    // height from model origin for swaying, 0 - disabled
	matdef_t	*effects;			// hit, impact, particle effects etc
	char		name[64];			// just a name of material
	uint32_t	hash;

	char		diffusemap[64];
	char		normalmap[64];
	char		glossmap[64];
	char		detailmap[64];
};

// matdef is physical properties description
matdef_t *COM_MatDefFromSurface(msurface_t *surf, const Vector &pointOnSurf);
matdef_t *COM_FindMatdef(const char *name);
matdef_t *COM_DefaultMatdef();
matdef_t *COM_BuiltinMatdef(matdef_builtin_e type);
const char *COM_MatdefStepSound(const matdef_t *mat, bool leftFoot, int random);	// NULL if there are no sounds
void COM_DumpMatdefs(const char *filter);
const std::vector<std::string> &COM_MatdefErrors();
void COM_PrecacheMaterialsSounds();
void COM_InitMatdef();

// matdesc is visual properties description
matdesc_t *COM_DefaultMatdesc();
void COM_LoadMaterials(const char *path);
matdesc_t *COM_FindMaterial(const char *texName);
matdesc_t *COM_FindMaterial(uint32_t matHash);
void COM_InitMaterials(matdesc_t *&matlist, int &matcount);
uint32_t COM_GetMaterialHash(matdesc_t *mat);

#endif//MATERIAL_H
