/*
world_scene.h - shared world rendering contract for BSP30 and PXWM worlds
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later

Both world loaders (the BSP30 adapter around the engine worldmodel and the PXWM
adapter in gl_pxwm.cpp) describe visible world surfaces through the same
renderer-side structures defined here. Shader directive resolution and uniform
binding live only in world_scene.cpp so that BSP30 and PXWM cannot drift apart
again: format checks belong to loaders, not to render passes.
*/

#pragma once

#include "gl_common.h"
#include "gl_local.h"
#include "gl_world.h"
#include "gl_shader.h"
#include "gl_cubemap.h"
#include "brush_material.h"
#include "texture_handle.h"
#include "cubemap.h"

#include <cstdint>
#include <string>
#include <vector>

// Canonical world vertex layout shared by the adapters. Attribute slots match
// the BSP30 world VBO (ATTR_INDEX_* in gl_shader.h): position, tangent,
// binormal, normal, diffuse/global UV, lightmap UV styles 0-1 and 2-3, light
// styles. PXWM vertices are converted to this layout by its loader adapter.
struct world_vertex_t
{
	Vector	position;
	Vector	tangent;
	Vector	binormal;
	Vector	normal;
	float	stcoord0[2];	// diffuse uv
	float	lmcoord0[4];	// lightmap uv styles 0-1
	float	lmcoord1[4];	// lightmap uv styles 2-3
	byte	styles[MAXLIGHTMAPS];
};

// Format-neutral per-surface render state. The BSP30 adapter fills this from
// msurface_t/mextrasurf_t, the PXWM adapter from its WorldScene surface.
struct world_surface_t
{
	material_t		*material = nullptr;
	int			surfflags = 0;		// SURF_* bits normalized by the loader adapter
	uint16_t		styles[MAXLIGHTMAPS] = {};	// LS_NONE terminated
	bool			hdr_lightmap = false;	// lightmap uses the linear float path
	bool			has_deluxemap = false;	// directed lightmap available
	bool			subview = false;	// mirror/portal/screen subview active
	int			cin_texturenum = 0;	// SURF_MOVIE cinematic index

	cl_entity_t		*entity = nullptr;	// owner entity (world entity for static geometry)
	const float		*model_matrix = nullptr;	// 16 floats, column-major; null = identity
	Vector			model_origin = g_vecZero;
	const terrain_t		*terrain = nullptr;	// landscape data when BRUSH_MULTI_LAYERS

	TextureHandle		diffuse;
	TextureHandle		subview_texture;
	TextureHandle		normalmap;
	TextureHandle		glossmap;
	TextureHandle		detailmap;
	TextureHandle		glowmap;
	TextureHandle		heightmap;
	TextureHandle		lightmap;
	TextureHandle		deluxemap;
	const float		*reflect_matrix = nullptr;	// 16 floats when subview
	mcubemap_t		*cubemap[2] = { nullptr, nullptr };

	float			texofs[2] = { 0.0f, 0.0f };
	float			lerp_factor = 0.0f;
	CDynLight		*light = nullptr;	// active light; null = RI->currentlight
};

struct world_shader_result_t
{
	word	program = 0;
	bool	use_screencopy = false;
	bool	additive = false;
	bool	use_cubemaps = false;
};

// Shared forward-shader resolver (extracted from Mod_ShaderSceneForward).
world_shader_result_t World_ResolveForwardShader( const world_surface_t &surface );

// Shared dynamic-light shader resolver (extracted from Mod_ShaderLightForward).
// Returns the light_bmodel uber-shader handle for the surface/light pair or 0.
word World_ResolveLightShader( CDynLight *dl, const world_surface_t &surface );

// Shared surface uniform/state binder (extracted from R_SetSurfaceUniforms).
// Also binds the shader, sets depth/alpha-test/cull state and world model origin.
void World_BindSurfaceUniforms( word hProgram, const world_surface_t &surface, bool force );

// Shared world pass states (Phase 2: one pass implementation for BSP30 and PXWM).
void World_BeginOpaquePass( void );
void World_EndOpaquePass( void );
void World_ApplyTranslucentState( word hProgram );
void World_EndTranslucentState( void );
void World_CaptureScreencopy( int x, int y, int w, int h, bool copy_color, bool copy_depth );

// Helpers shared with the loaders.
cl_entity_t *World_SurfaceEntity( const world_surface_t &surface );

// entity 0, or an empty stand-in while the client has no entities yet: a server that starts with
// another number of players loads the map and its models before that
cl_entity_t *R_WorldEntity( void );
void World_MapPxwmMaterial( material_t *mat, const char *name, const uint32_t pxwm_flags, const uint32_t pxwm_surface_flags, bool *flags_reported );
void World_ApplyMaterialDesc( material_t *mat, const matdesc_t *desc );
// replaces the colour of a liquid texture with the one of scripts/liquid_colors.txt
void World_OverrideLiquidColor( const char *texture, byte *color );
void World_ComputeVertexBasis( world_vertex_t &vertex );
void World_SelectCubemaps( const Vector &center, const Vector *plane_normal, mcubemap_t **out0, mcubemap_t **out1, float &lerp_factor );
void World_TransformBounds( const Vector &mins, const Vector &maxs, const float *matrix, Vector &outmins, Vector &outmaxs );

// PXWM loader adapter scene data (Phase 1 IR). BSP30 keeps referencing the
// engine worldmodel through the thin adapter in gl_world_new.cpp until the
// BSP30 loader is migrated onto the same container.
struct brushdecal_s;

struct world_scene_surface_t
{
	world_surface_t		render;
	uint64_t		cell_id = 0;
	uint64_t		owner_id = 0;
	int			submodel = 0;		// N of the owning "*N" brush model, 0 = static world
	int			texture_width = 0;	// texel size used by the compiler (conveyor speed)
	int			texture_height = 0;
	std::string		texture_name;
	bool			water_sides = false;	// drawn only for entities with EF_WATERSIDES
	material_t		*base_material = nullptr;	// first frame of animated textures
	uint32_t		first_index = 0;
	uint32_t		index_count = 0;
	Vector			center = g_vecZero;
	Vector			normal = g_vecZero;
	Vector			bounds_min = g_vecZero;
	Vector			bounds_max = g_vecZero;
	float			frame_matrix[16] = {};	// per-frame owner transform (0x4 owner)
	bool			is_liquid = false;
	float			uv_density = 0.0f;	// texture coordinates per unit (gl_texture_stream)
	struct brushdecal_s	*decals = nullptr;	// PXWM surface decal list (gl_decals)
	msurface_t		*special = nullptr;	// mirror/portal/screen/movie state for the shared subview code
	std::vector<msurface_t *>	puddles;		// reflection planes of puddle decals
	uint32_t		first_grass = 0;	// range of grass patches (gl_grass)
	uint32_t		num_grass = 0;
	std::vector<uint64_t>	merged_cells;		// further cells joined into this surface
	shader_t		forward_scene[2];	// two for mirrors
	word			last_render_mode = 0;
	material_t		*last_material = nullptr;
};

struct world_lightmap_t
{
	TextureHandle		texture;
	bool			hdr = true;
};

struct world_scene_t
{
	bool				active = false;
	std::vector<world_vertex_t>	vertices;
	std::vector<uint32_t>		indices;
	std::vector<world_scene_surface_t> surfaces;
	std::vector<world_lightmap_t>	lightmaps;
	std::vector<material_t *>	materials;

	uint32_t			vao = 0;
	uint32_t			vbo = 0;
	uint32_t			ibo = 0;
};

void WorldScene_SetupSkyView( void );
bool WorldScene_HasLightProbes( void );
bool WorldScene_SampleLightProbe( const Vector &point, mstudiolight_t *light );
void WorldScene_BuildDrawLists( void );
