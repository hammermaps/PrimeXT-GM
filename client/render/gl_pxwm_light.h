/*
gl_pxwm_light.h - CPU lightmap sampling and ambient probes of PXWM worlds
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/
#pragma once

#include "worldformat/pxwm.h"
#include <vector>

struct pxwm_light_page_t
{
	int			width = 0;
	int			height = 0;
	std::vector<uint8_t>	rgb;
};

struct pxwm_light_vertex_t
{
	Vector	position, tangent, binormal, normal;
	float	uv[MAXLIGHTMAPS * 2] = {};
};

struct pxwm_light_hit_t
{
	float	fraction = 1.0f;
	bool	sky = false;
	bool	lit = false;		// surface has a lightmap
	bool	has_deluxe = false;
	uint16_t	styles[MAXLIGHTMAPS] = {};
	byte	color[MAXLIGHTMAPS][3] = {};
	byte	deluxe[MAXLIGHTMAPS][3] = {};
	Vector	average[MAXLIGHTMAPS];	// texture gamma, 0..255
	Vector	tangent, binormal, normal;
};

void Pxwm_FreeLighting( void );
int Pxwm_AddLightPage( const pxwm::LightmapPage &page );
const pxwm_light_page_t *Pxwm_GetLightPage( int page );	// NULL if there is no such page
void Pxwm_AddLightMesh( int submodel, int page, int deluxe, const uint16_t styles[MAXLIGHTMAPS], bool sky,
	std::vector<pxwm_light_vertex_t> vertices, const std::vector<uint32_t> &indices );
void Pxwm_FinishLighting( const pxwm::World &world );
bool Pxwm_HasBakedLighting( void );
bool Pxwm_TraceLight( int submodel, const Vector &start, const Vector &end, bool average, pxwm_light_hit_t &hit );
bool Pxwm_SampleAmbient( const Vector &point, Vector ambient[6] );
