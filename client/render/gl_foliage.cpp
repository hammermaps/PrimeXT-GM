/*
gl_foliage.cpp - trees and bushes
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "hud.h"
#include "utils.h"
#include "const.h"
#include "com_model.h"
#include "gl_local.h"
#include "gl_foliage.h"
#include "gl_gpu_timer.h"
#include "gl_shader.h"
#include "gl_cvars.h"
#include "gl_weather_surface.h"
#include "gl_debug.h"
#include "gl_pxwm.h"
#include "gl_world.h"
#include "gl_grass.h"
#include "r_studioint.h"
#include "studio.h"
#include "studio_material.h"
#include "world_scene.h"
#include "foliage_profiles.h"
#include <stringlib.h>
#include <algorithm>
#include <chrono>
#include <map>
#include <memory>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

extern engine_studio_api_t IEngineStudio;

#define FOLIAGE_PATCH_SIZE	1024.0f	// plants of one patch are culled together
#define FOLIAGE_LOD_DIST	12.0f	// the flat image starts at this many radii of the plant
#define FOLIAGE_VANISH_DIST	250.0f	// and at this distance the plant is only a few pixels high and goes away
#define FOLIAGE_SMALL_SIZE	48.0f	// r_foliage_density thins out models up to this radius
#define FOLIAGE_SHADOW_SIZE	16.0f	// flowers and grass with a smaller radius don't cast shadows
#define FOLIAGE_LOD_BLEND	0.15f	// share of a level where it changes to the next one
#define FOLIAGE_MAX_LODS	4		// meshes of one model, the flat image comes on top
#define FOLIAGE_MAX_PLANTS	200000
#define FOLIAGE_AREA	( 1024.0f * 1024.0f )	// the density in foliage.txt counts plants per this area

// must match foliage.h
#define FOLIAGE_VIEWS	16
#define FOLIAGE_VIEW_COLUMNS	8

#define SF_FOLIAGE_NOSHADOW	BIT( 0 )

enum { PASS_SCENE = 0, PASS_DEPTH, PASS_SPOT, PASS_OMNI, PASS_PROJ, PASS_COUNT };

struct foliage_vert_t
{
	Vector	position;
	Vector	normal;
	float	texcoord[2];
};

// what the graphics card gets for each plant that is drawn
struct foliage_instance_t
{
	Vector	origin;
	float	scale;
	float	yaw[2];		// cosine, sine
	float	fade;		// see FoliageFade in foliage.h
	float	phase;		// of the wind
	Vector	ambientUp;
	Vector	ambientDown;
	Vector	direct;
	Vector	lightDir;
};

struct foliage_mesh_t
{
	TextureHandle	diffuse;
	TextureHandle	normals;		// flat image only
	uint32_t		firstIndex = 0;
	uint32_t		numIndices = 0;
	bool		masked = false;
	bool		twosided = false;
	shader_t		shaders[PASS_COUNT][2];	// second one for plants between two levels
};

struct foliage_model_t
{
	std::string	name;
	float		radius = 0.0f;	// around the center
	Vector		center;
	std::vector<std::vector<foliage_mesh_t>> lods;	// the last one is the flat image
	uint32_t		vao = 0, vbo = 0, ibo = 0;
	TextureHandle	impostor[2];
	std::vector<foliage_instance_t> batches[FOLIAGE_MAX_LODS + 1][2];	// of the current pass
};

struct foliage_plant_t
{
	foliage_instance_t	instance;
	uint16_t		model;
	bool		noshadow;
};

struct foliage_patch_t
{
	Vector	mins, maxs;
	uint32_t	first, count;
	uint32_t	fixed;		// the first ones are always drawn
	float	maxDist;	// where the largest plant goes away
};

struct foliage_request_t	// a plant that has to be placed
{
	uint16_t	model;
	bool	noshadow;
	bool	scattered;	// not placed by hand
	Vector	origin;
	float	yaw, scale;
};

static struct
{
	bool	place;			// the map is new
	bool	light;			// the light has to be read again
	float	lodScale;			// of the current frame
	float	maxDist;			// 0 is without limit
	uint32_t	instanceBuffer;
	std::vector<std::unique_ptr<foliage_model_t>> models;
	std::vector<foliage_plant_t>	plants;	// sorted by patches
	std::vector<foliage_patch_t>	patches;
	std::vector<byte>		visible;	// patches that may be seen from this cell (PXWM)
	uint64_t	viewCell;
} g_foliage;

/*
==============================================================================

 MODELS

==============================================================================
*/
static matrix3x4 R_FoliageBone( const studiohdr_t *header, int num )
{
	const mstudiobone_t *bone = (const mstudiobone_t *)((const byte *)header + header->boneindex ) + num;
	float value[6];

	// first frame of the first sequence
	const mstudioanim_t *anim = nullptr;
	if( header->numseq > 0 )
	{
		const mstudioseqdesc_t *seq = (const mstudioseqdesc_t *)((const byte *)header + header->seqindex );
		if( seq->seqgroup == 0 && seq->animindex > 0 )
			anim = (const mstudioanim_t *)((const byte *)header + seq->animindex ) + num;
	}

	for( int i = 0; i < 6; i++ )
	{
		value[i] = bone->value[i];
		if( !anim || !anim->offset[i] )
			continue;
		const mstudioanimvalue_t *data = (const mstudioanimvalue_t *)((const byte *)anim + anim->offset[i] );
		if( data->num.valid > 0 )
			value[i] += data[1].value * bone->scale[i];
	}

	const matrix3x4 local( Vector( value[0], value[1], value[2] ), Radian( value[3], value[4], value[5] ));
	if( bone->parent < 0 )
		return local;
	return R_FoliageBone( header, bone->parent ).ConcatTransforms( local );
}

bool R_StudioModelTriangles( const char *name, int body, std::vector<Vector> &triangles )
{
	int index = 0;
	model_t *mod = gEngfuncs.CL_LoadModel( name, &index );
	const studiohdr_t *header = mod && mod->type == mod_studio ? (const studiohdr_t *)IEngineStudio.Mod_Extradata( mod ) : nullptr;
	if( !header )
		return false;

	const byte *base = (const byte *)header;
	const mstudiobodyparts_t *parts = (const mstudiobodyparts_t *)( base + header->bodypartindex );
	const mstudiotexture_t *textures = (const mstudiotexture_t *)( base + header->textureindex );
	const short *skins = (const short *)( base + header->skinindex );
	const bool weighted = FBitSet( header->flags, STUDIO_HAS_BONEWEIGHTS );
	std::vector<matrix3x4> bones;
	for( int i = 0; i < header->numbones; i++ )
		bones.push_back( R_FoliageBone( header, i ));

	for( int i = 0; i < header->numbodyparts; i++ )
	{
		if( parts[i].nummodels <= 0 )
			continue;
		const mstudiomodel_t *submodel = (const mstudiomodel_t *)( base + parts[i].modelindex ) + ( body / Q_max( parts[i].base, 1 )) % parts[i].nummodels;
		const Vector *positions = (const Vector *)( base + submodel->vertindex );
		const byte *vertBone = base + submodel->vertinfoindex;

		for( int m = 0; m < submodel->nummesh; m++ )
		{
			const mstudiomesh_t *mesh = (const mstudiomesh_t *)( base + submodel->meshindex ) + m;
			if( header->numtextures > 0 && FBitSet( textures[skins[mesh->skinref]].flags, STUDIO_NF_MASKED|STUDIO_NF_ADDITIVE ))
				continue;

			const short *cmds = (const short *)( base + mesh->triindex );
			while( int count = *cmds++ )
			{
				const bool strip = count > 0;
				Vector first, last[2];
				count = abs( count );
				for( int j = 0; j < count; j++, cmds += 4 )
				{
					const Vector pos = weighted ? positions[cmds[0]] : bones[vertBone[cmds[0]]].VectorTransform( positions[cmds[0]] );
					if( j == 0 )
						first = pos;
					if( j >= 2 )
						triangles.insert( triangles.end(), { strip ? last[0] : first, last[1], pos } );
					last[0] = last[1];
					last[1] = pos;
				}
			}
		}
	}
	return true;
}

static void R_AddFoliageSubmodel( const model_t *mod, const studiohdr_t *header, const mstudiomodel_t *submodel, const std::vector<matrix3x4> &bones,
	std::vector<foliage_vert_t> &verts, std::vector<uint32_t> &indices, std::vector<foliage_mesh_t> &meshes )
{
	const byte *base = (const byte *)header;
	const Vector *positions = (const Vector *)( base + submodel->vertindex );
	const Vector *normals = (const Vector *)( base + submodel->normindex );
	const byte *vertBone = base + submodel->vertinfoindex;
	const byte *normBone = base + submodel->norminfoindex;
	const short *skins = (const short *)( base + header->skinindex );
	const mstudiomaterial_t *materials = (const mstudiomaterial_t *)mod->materials;
	const bool weighted = FBitSet( header->flags, STUDIO_HAS_BONEWEIGHTS );	// vertices are stored in the reference pose

	for( int i = 0; i < submodel->nummesh; i++ )
	{
		const mstudiomesh_t *mesh = (const mstudiomesh_t *)( base + submodel->meshindex ) + i;
		const mstudiomaterial_t *mat = &materials[skins[mesh->skinref]];
		const mstudiotexture_t *texture = mat->pSource;
		const short *cmds = (const short *)( base + mesh->triindex );
		foliage_mesh_t out;

		out.diffuse = mat->gl_diffuse_id;
		out.masked = FBitSet( mat->flags, STUDIO_NF_MASKED );
		out.twosided = FBitSet( mat->flags, STUDIO_NF_TWOSIDE );
		out.firstIndex = indices.size();

		while( int count = *cmds++ )
		{
			const bool strip = count > 0;
			const uint32_t first = verts.size();
			count = abs( count );

			for( int j = 0; j < count; j++, cmds += 4 )
			{
				foliage_vert_t vert;
				vert.position = positions[cmds[0]];
				vert.normal = normals[cmds[1]];
				if( !weighted )
				{
					vert.position = bones[vertBone[cmds[0]]].VectorTransform( vert.position );
					vert.normal = bones[normBone[cmds[1]]].VectorRotate( vert.normal );
				}
				if( fabs( vert.normal.Length() - 1.0f ) > 0.1f )
					vert.normal = Vector( 0.0f, 0.0f, 1.0f );
				if( FBitSet( texture->flags, STUDIO_NF_UV_COORDS ))
				{
					vert.texcoord[0] = HalfToFloat( cmds[2] );
					vert.texcoord[1] = HalfToFloat( cmds[3] );
				}
				else
				{
					vert.texcoord[0] = cmds[2] / (float)texture->width;
					vert.texcoord[1] = cmds[3] / (float)texture->height;
				}
				verts.push_back( vert );

				if( j < 2 )
					continue;
				const uint32_t last = first + j;
				if( !strip )
					indices.insert( indices.end(), { first, last - 1, last } );
				else if( j & 1 )
					indices.insert( indices.end(), { last - 1, last - 2, last } );
				else indices.insert( indices.end(), { last - 2, last - 1, last } );
			}
		}

		out.numIndices = indices.size() - out.firstIndex;
		if( out.numIndices )
			meshes.push_back( out );
	}
}

// texels without a surface get the color of their neighbors, else the mipmaps show a border
static void R_FillFoliageImage( std::vector<byte> &pixels, int width, int height )
{
	uint64_t sum[3] = {}, count = 0;

	for( size_t i = 0; i < pixels.size(); i += 4 )
	{
		if( !pixels[i+3] )
			continue;
		for( int c = 0; c < 3; c++ )
			sum[c] += pixels[i+c];
		count++;
	}
	if( !count )
		return;

	std::vector<byte> filled( width * height );
	for( int i = 0; i < width * height; i++ )
	{
		filled[i] = pixels[i*4+3] != 0;
		for( int c = 0; c < 3 && !filled[i]; c++ )
			pixels[i*4+c] = sum[c] / count;
	}

	for( int pass = 0; pass < 8; pass++ )
	{
		const std::vector<byte> before = filled;
		for( int y = 1; y < height - 1; y++ )
		{
			for( int x = 1; x < width - 1; x++ )
			{
				const int i = y * width + x;
				if( before[i] )
					continue;
				int near[3] = {}, num = 0;
				for( int n : { i - 1, i + 1, i - width, i + width } )
				{
					if( !before[n] )
						continue;
					for( int c = 0; c < 3; c++ )
						near[c] += pixels[n*4+c];
					num++;
				}
				if( !num )
					continue;
				for( int c = 0; c < 3; c++ )
					pixels[i*4+c] = near[c] / num;
				filled[i] = 1;
			}
		}
	}
}

/*
================
R_CaptureFoliage

draws the model from all sides into the textures of its flat image
================
*/
static bool R_CaptureFoliage( foliage_model_t &model, const std::vector<foliage_mesh_t> &meshes, float radius, float bottom, float top )
{
	const int size = model.radius > 96.0f ? 256 : model.radius > 32.0f ? 128 : 64; // pixels of one view
	const int width = size * FOLIAGE_VIEW_COLUMNS;
	const int height = size * FOLIAGE_VIEWS / FOLIAGE_VIEW_COLUMNS;
	const GLuint previous = glState.frameBuffer;
	bool success = true;

	TextureHandle color = CREATE_TEXTURE( "*foliage_color", width, height, NULL, TF_COLORBUFFER|TF_HAS_ALPHA );
	TextureHandle depth = CREATE_TEXTURE( "*foliage_depth", width, height, NULL, TF_RT_DEPTH );
	gl_drawbuffer_t *buffer = GL_AllocDrawbuffer( "*foliage_capture", width, height, 1 );

	if( !buffer || !color.Initialized() || !depth.Initialized( ))
		return false;

	GL_AttachColorTextureToFBO( buffer, color, 0 );
	GL_AttachDepthTextureToFBO( buffer, depth );
	GL_BindFBO( buffer->id );
	success = pglCheckFramebufferStatus( GL_FRAMEBUFFER_EXT ) == GL_FRAMEBUFFER_COMPLETE_EXT;

	pglMatrixMode( GL_MODELVIEW );
	pglPushMatrix();
	pglLoadIdentity();
	pglMatrixMode( GL_PROJECTION );
	pglPushMatrix();
	pglDisable( GL_SCISSOR_TEST );
	GL_ClipPlane( false );
	GL_AlphaTest( GL_FALSE );
	GL_Blend( GL_FALSE );
	GL_DepthTest( GL_TRUE );
	GL_DepthMask( GL_TRUE );
	GL_DepthRange( 0.0f, 1.0f );
	GL_Cull( GL_NONE );
	pglBindVertexArray( model.vao );

	std::vector<byte> pixels( width * height * 4 );
	for( int image = 0; image < 2 && success; image++ )
	{
		pglViewport( 0, 0, width, height );
		pglClearColor( 0.0f, 0.0f, 0.0f, 0.0f );
		pglClear( GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT );

		for( int view = 0; view < FOLIAGE_VIEWS; view++ )
		{
			const float angle = view * M_PI * 2.0f / FOLIAGE_VIEWS;
			const Vector dir( cos( angle ), sin( angle ), 0.0f );	// to the viewer
			const Vector right( -dir.y, dir.x, 0.0f );
			const float scale = 2.0f / ( top - bottom );
			// orthographic, columns first
			const GLfloat matrix[16] = {
				right.x / radius, 0.0f, -dir.x / ( radius * 2.0f ), 0.0f,
				right.y / radius, 0.0f, -dir.y / ( radius * 2.0f ), 0.0f,
				0.0f, scale, 0.0f, 0.0f,
				0.0f, -bottom * scale - 1.0f, 0.0f, 1.0f
			};
			pglMatrixMode( GL_PROJECTION );
			pglLoadMatrixf( matrix );
			pglViewport(( view % FOLIAGE_VIEW_COLUMNS ) * size, ( view / FOLIAGE_VIEW_COLUMNS ) * size, size, size );

			for( const foliage_mesh_t &mesh : meshes )
			{
				char options[MAX_OPTIONS_LENGTH] = "";
				if( mesh.masked )
					GL_AddShaderDirective( options, "FOLIAGE_MASKED" );
				if( image == 1 )
					GL_AddShaderDirective( options, "FOLIAGE_NORMALS" );
				const word shader = GL_FindUberShader( "forward/foliage_capture", options );
				if( !shader )
				{
					success = false;
					break;
				}
				GL_BindShader( &glsl_programs[shader] );
				for( int i = 0; i < RI->currentshader->numUniforms; i++ )
				{
					if( RI->currentshader->uniforms[i].type == UT_COLORMAP )
						RI->currentshader->uniforms[i].SetValue( mesh.diffuse.ToInt( ));
				}
				pglDrawElements( GL_TRIANGLES, mesh.numIndices, GL_UNSIGNED_INT, (const void *)( mesh.firstIndex * sizeof( uint32_t )));
			}
		}

		pglReadPixels( 0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data( ));
		R_FillFoliageImage( pixels, width, height );
		model.impostor[image] = CREATE_TEXTURE( va( "*foliage_%s_%i", model.name.c_str(), image ), width, height, pixels.data(), TF_CLAMP|TF_HAS_ALPHA );
		success = success && model.impostor[image].Initialized();
	}

	GL_CleanupDrawState();
	pglMatrixMode( GL_PROJECTION );
	pglPopMatrix();
	pglMatrixMode( GL_MODELVIEW );
	pglPopMatrix();
	GL_Cull( GL_FRONT );
	GL_BindFBO( previous );
	GL_FreeDrawbuffer( buffer );
	FREE_TEXTURE( color );
	FREE_TEXTURE( depth );
	return success;
}

static void R_FreeFoliageModel( foliage_model_t &model )
{
	if( model.vao ) pglDeleteVertexArrays( 1, &model.vao );
	if( model.vbo ) pglDeleteBuffersARB( 1, &model.vbo );
	if( model.ibo ) pglDeleteBuffersARB( 1, &model.ibo );
	for( TextureHandle &texture : model.impostor )
	{
		if( texture.Initialized( ))
			FREE_TEXTURE( texture );
	}
}

static std::unique_ptr<foliage_model_t> R_LoadFoliageModel( const char *name )
{
	int index = 0;
	model_t *mod = gEngfuncs.CL_LoadModel( name, &index );
	if( !mod || mod->type != mod_studio || !mod->materials )
	{
		ALERT( at_warning, "foliage: %s is not a studio model\n", name );
		return nullptr;
	}

	const studiohdr_t *header = (const studiohdr_t *)IEngineStudio.Mod_Extradata( mod );
	if( !header )
		return nullptr;

	auto model = std::make_unique<foliage_model_t>();
	std::vector<foliage_vert_t> verts;
	std::vector<uint32_t> indices;
	std::vector<matrix3x4> bones;
	model->name = name;
	for( int i = 0; i < header->numbones; i++ )
		bones.push_back( R_FoliageBone( header, i ));

	// the body part "studioLOD" holds the levels of detail, everything else is drawn with each of them
	const mstudiobodyparts_t *parts = (const mstudiobodyparts_t *)((const byte *)header + header->bodypartindex );
	int numLods = 1;
	for( int i = 0; i < header->numbodyparts; i++ )
	{
		if( !Q_stricmp( parts[i].name, "studioLOD" ))
			numLods = bound( 1, parts[i].nummodels, FOLIAGE_MAX_LODS );
	}
	for( int lod = 0; lod < numLods; lod++ )
	{
		std::vector<foliage_mesh_t> meshes;
		for( int i = 0; i < header->numbodyparts; i++ )
		{
			const mstudiomodel_t *submodels = (const mstudiomodel_t *)((const byte *)header + parts[i].modelindex );
			const bool isLod = !Q_stricmp( parts[i].name, "studioLOD" );
			if( parts[i].nummodels > 0 )
				R_AddFoliageSubmodel( mod, header, &submodels[isLod ? lod : 0], bones, verts, indices, meshes );
		}
		if( !meshes.empty( ))
			model->lods.push_back( meshes );
	}
	if( model->lods.empty( ))
	{
		ALERT( at_warning, "foliage: %s has no triangles\n", name );
		return nullptr;
	}

	float side = 1.0f;
	Vector mins, maxs;
	ClearBounds( mins, maxs );
	for( const foliage_vert_t &vert : verts )
	{
		AddPointToBounds( vert.position, mins, maxs );
		side = Q_max( side, vert.position.Length2D( ));
	}
	model->center = ( mins + maxs ) * 0.5f;
	for( const foliage_vert_t &vert : verts )
		model->radius = Q_max( model->radius, ( vert.position - model->center ).Length( ));

	// leave a border around the images, the mipmaps mix the neighbors
	side *= 1.05f;
	const float border = Q_max( 1.0f, ( maxs.z - mins.z ) * 0.03f );
	const float bottom = mins.z - border, top = maxs.z + border;
	foliage_mesh_t quad;
	const uint32_t corner = verts.size();
	for( int i = 0; i < 4; i++ )
	{
		const bool r = ( i == 1 || i == 2 ), t = ( i >= 2 );
		foliage_vert_t vert = { Vector( r ? side : -side, 0.0f, t ? top : bottom ), Vector( 0.0f, 0.0f, 1.0f ), { r ? 1.0f : 0.0f, t ? 1.0f : 0.0f }};
		verts.push_back( vert );
	}
	quad.firstIndex = indices.size();
	quad.numIndices = 6;
	quad.masked = quad.twosided = true;
	for( uint32_t i : { 0, 1, 2, 0, 2, 3 } )
		indices.push_back( corner + i );

	GL_CheckVertexArrayBinding();
	pglGenBuffersARB( 1, &model->vbo );
	pglGenBuffersARB( 1, &model->ibo );
	pglGenVertexArrays( 1, &model->vao );
	pglBindVertexArray( model->vao );
	pglBindBufferARB( GL_ARRAY_BUFFER_ARB, model->vbo );
	pglBufferDataARB( GL_ARRAY_BUFFER_ARB, verts.size() * sizeof( foliage_vert_t ), verts.data(), GL_STATIC_DRAW_ARB );
	pglBindBufferARB( GL_ELEMENT_ARRAY_BUFFER_ARB, model->ibo );
	pglBufferDataARB( GL_ELEMENT_ARRAY_BUFFER_ARB, indices.size() * sizeof( uint32_t ), indices.data(), GL_STATIC_DRAW_ARB );
	pglVertexAttribPointerARB( ATTR_INDEX_POSITION, 3, GL_FLOAT, GL_FALSE, sizeof( foliage_vert_t ), (void *)offsetof( foliage_vert_t, position ));
	pglEnableVertexAttribArrayARB( ATTR_INDEX_POSITION );
	pglVertexAttribPointerARB( ATTR_INDEX_NORMAL, 3, GL_FLOAT, GL_FALSE, sizeof( foliage_vert_t ), (void *)offsetof( foliage_vert_t, normal ));
	pglEnableVertexAttribArrayARB( ATTR_INDEX_NORMAL );
	pglVertexAttribPointerARB( ATTR_INDEX_TEXCOORD0, 2, GL_FLOAT, GL_FALSE, sizeof( foliage_vert_t ), (void *)offsetof( foliage_vert_t, texcoord ));
	pglEnableVertexAttribArrayARB( ATTR_INDEX_TEXCOORD0 );
	pglBindVertexArray( GL_FALSE );
	pglBindBufferARB( GL_ARRAY_BUFFER_ARB, 0 );

	if( R_CaptureFoliage( *model, model->lods[0], side, bottom, top ))
	{
		quad.diffuse = model->impostor[0];
		quad.normals = model->impostor[1];
		model->lods.push_back( { quad } );
	}
	else ALERT( at_warning, "foliage: no flat image for %s\n", name );

	return model;
}

// returns the number of the model or -1
static int R_FindFoliageModel( const char *name, std::map<std::string, int> &known )
{
	const auto it = known.find( name );
	if( it != known.end( ))
		return it->second;

	int num = -1;
	if( auto model = R_LoadFoliageModel( name ))
	{
		num = g_foliage.models.size();
		g_foliage.models.push_back( std::move( model ));
	}
	known[name] = num;
	return num;
}

/*
==============================================================================

 PLACEMENT

==============================================================================
*/
static void R_ReadFoliageEntities( std::vector<foliage_request_t> &plants, std::map<std::string, int> &known )
{
	char *data = worldmodel->entities;
	char token[2048], key[256];

	while( data && ( data = COM_ParseFile( data, token )) != NULL )
	{
		std::string model;
		foliage_request_t plant = { 0, false, false, g_vecZero, 0.0f, 1.0f };
		bool foliage = false;

		if( token[0] != '{' )
			return;
		while(( data = COM_ParseFile( data, token )) != NULL && token[0] != '}' )
		{
			Q_strncpy( key, token, sizeof( key ));
			if(( data = COM_ParseFile( data, token )) == NULL )
				return;
			if( !Q_strcmp( key, "classname" ))
				foliage = !Q_strcmp( token, "env_foliage" );
			else if( !Q_strcmp( key, "model" ))
				model = token;
			else if( !Q_strcmp( key, "origin" ))
				plant.origin = Q_atov( token );
			else if( !Q_strcmp( key, "angles" ))
				plant.yaw = Q_atov( token ).y;
			else if( !Q_strcmp( key, "angle" ))
				plant.yaw = Q_atof( token );
			else if( !Q_strcmp( key, "scale" ))
				plant.scale = Q_atof( token );
			else if( !Q_strcmp( key, "spawnflags" ))
				plant.noshadow = FBitSet( Q_atoi( token ), SF_FOLIAGE_NOSHADOW );
		}

		if( !foliage || model.empty() || plants.size() >= FOLIAGE_MAX_PLANTS )
			continue;
		const int num = R_FindFoliageModel( model.c_str(), known );
		if( num < 0 )
			continue;
		plant.model = num;
		plant.scale = plant.scale > 0.0f ? bound( 0.01f, plant.scale, 16.0f ) : 1.0f;
		plants.push_back( plant );
	}
}

static float R_FoliageRandom( uint32_t &seed )
{
	// own generator, the places must not depend on the C library
	seed ^= seed << 13;
	seed ^= seed >> 17;
	seed ^= seed << 5;
	return ( seed >> 8 ) * ( 1.0f / 16777216.0f );
}

// smooth noise from 0 to 1, for plants that grow in groups
static float R_FoliageNoise( float x, float y, uint32_t seed )
{
	const int cx = (int)floor( x ), cy = (int)floor( y );
	auto corner = [&]( int dx, int dy )
	{
		uint32_t h = ( uint32_t( cx + dx ) * 374761393u + uint32_t( cy + dy ) * 668265263u ) ^ seed;
		h = ( h ^ ( h >> 13 )) * 1274126177u;
		return (( h ^ ( h >> 16 )) & 0xFFFF ) * ( 1.0f / 65535.0f );
	};
	float u = x - cx, v = y - cy;
	u = u * u * ( 3.0f - 2.0f * u );
	v = v * v * ( 3.0f - 2.0f * v );
	const float low = corner( 0, 0 ) + ( corner( 1, 0 ) - corner( 0, 0 )) * u;
	const float high = corner( 0, 1 ) + ( corner( 1, 1 ) - corner( 0, 1 )) * u;
	return low + ( high - low ) * v;
}

// plants on all PXWM surfaces with a certain texture
static void R_ScatterFoliage( std::vector<foliage_request_t> &plants, std::map<std::string, int> &known )
{
	const world_scene_t *scene = Pxwm_IsWorldLoaded() ? Pxwm_GetRenderScene() : nullptr;
	if( !scene )
		return;

	char map[64];
	COM_FileBase( worldmodel->name, map );
	const std::string files[2] = { "scripts/foliage.txt", std::string( "maps/" ) + map + "_foliage.txt" };
	CFoliageProfiles profiles;
	for( const std::string &name : files )
	{
		char *file = (char *)gEngfuncs.COM_LoadFile( (char *)name.c_str(), 5, NULL );
		if( !file )
			continue;
		const std::string error = profiles.Parse( file );
		if( !error.empty( ))
			ALERT( at_warning, "%s: %s\n", name.c_str(), error.c_str( ));
		gEngfuncs.COM_FreeFile( file );
	}

	const char *wanted = r_foliage_profile->string;
	struct job_t { std::string texture; CFoliageProfiles::plant_t plant; };
	std::vector<job_t> jobs;
	for( const CFoliageProfiles::texture_t &texture : profiles.textures )
	{
		const std::string name = wanted[0] ? wanted : texture.profile;
		std::vector<CFoliageProfiles::plant_t> found;
		if( name == "none" )
			continue;
		if( !profiles.Find( name, texture.density, found ))
		{
			std::string all;
			for( const std::string &other : profiles.Names( ))
				all += " " + other;
			ALERT( at_warning, "foliage: profile %s doesn't exist or includes a missing one, there are:%s\n", name.c_str(), all.c_str( ));
		}
		for( const auto &plant : found )
			jobs.push_back( { texture.name, plant } );
	}

	uint32_t line = 0;
	for( const job_t &job : jobs )
	{
		const CFoliageProfiles::plant_t &entry = job.plant;
		int num = -1;
		uint32_t seed = ( (uint32_t)abs( entry.seed ) + 1 ) * 2654435761u + ++line;
		const uint32_t groups = seed;
		float open = 0.0f;	// part of a plant that is left over from the last triangles
		for( const world_scene_surface_t &surface : scene->surfaces )
		{
			if( surface.is_liquid || surface.submodel > 0 || Q_stricmp( surface.texture_name.c_str(), job.texture.c_str( )))
				continue;
			if( num < 0 && ( num = R_FindFoliageModel( entry.model.c_str(), known )) < 0 )
				break;

			for( uint32_t k = surface.first_index; k + 2 < surface.first_index + surface.index_count; k += 3 )
			{
				const Vector &v0 = scene->vertices[scene->indices[k+0]].position;
				const Vector e1 = scene->vertices[scene->indices[k+1]].position - v0;
				const Vector e2 = scene->vertices[scene->indices[k+2]].position - v0;
				if( scene->vertices[scene->indices[k]].normal.z < 0.7f )
					continue; // too steep

				open += CrossProduct( e1, e2 ).Length() * 0.5f * Q_max( 0.0f, entry.density ) / FOLIAGE_AREA;
				for( ; open >= 1.0f && plants.size() < FOLIAGE_MAX_PLANTS; open -= 1.0f )
				{
					float u = R_FoliageRandom( seed ), v = R_FoliageRandom( seed );
					if( u + v > 1.0f )
					{
						u = 1.0f - u;
						v = 1.0f - v;
					}
					const Vector origin = v0 + e1 * u + e2 * v;
					if( entry.groups > 0.0f && R_FoliageNoise( origin.x / entry.groups, origin.y / entry.groups, groups ) < 0.6f )
						continue;
					foliage_request_t plant = { (uint16_t)num, false, true, origin, R_FoliageRandom( seed ) * 360.0f, 0.0f };
					plant.scale = bound( 0.01f, entry.minScale + ( entry.maxScale - entry.minScale ) * R_FoliageRandom( seed ), 16.0f );
					plants.push_back( plant );
				}
			}
		}
	}
}

static void R_ReadFoliageLight( void )
{
	for( foliage_plant_t &plant : g_foliage.plants )
	{
		foliage_instance_t &out = plant.instance;
		mstudiolight_t light;
		R_LightForStudio( out.origin + Vector( 0.0f, 0.0f, 8.0f ), &light, false );

		const float ambient = light.ambientlight / 255.0f;
		const Vector side = ( light.ambient[0] + light.ambient[1] + light.ambient[2] + light.ambient[3] ) * 0.25f;
		out.ambientUp = ( light.ambient[4] + side ) * 0.5f * ambient;
		out.ambientDown = ( light.ambient[5] + side ) * 0.5f * ambient;
		out.direct = light.diffuse * ( light.shadelight / 255.0f );
		out.lightDir = light.normal.Length() > 0.01f ? light.normal.Normalize() : Vector( 0.0f, 0.0f, 1.0f );
	}
}

static void R_FreeFoliage( void )
{
	for( auto &model : g_foliage.models )
		R_FreeFoliageModel( *model );
	g_foliage.models.clear();
	g_foliage.plants.clear();
	g_foliage.patches.clear();
	g_foliage.visible.clear();
}

static void R_PlaceFoliage( void )
{
	const auto start = std::chrono::steady_clock::now();
	std::vector<foliage_request_t> requests;
	std::map<std::string, int> known;

	R_FreeFoliage();
	R_ReadFoliageEntities( requests, known );
	R_ScatterFoliage( requests, known );
	if( requests.empty( ))
		return;

	std::map<std::tuple<int, int, int>, std::vector<const foliage_request_t *>> patches;	// one model each
	for( const foliage_request_t &plant : requests )
		patches[{ plant.model, (int)floor( plant.origin.x / FOLIAGE_PATCH_SIZE ), (int)floor( plant.origin.y / FOLIAGE_PATCH_SIZE )}].push_back( &plant );

	g_foliage.plants.reserve( requests.size( ));
	uint32_t seed = 1;
	for( auto &it : patches )
	{
		foliage_patch_t patch;
		patch.first = g_foliage.plants.size();
		patch.count = it.second.size();
		patch.maxDist = 0.0f;

		// any first part of the scattered plants has to cover the whole patch
		const auto scattered = std::stable_partition( it.second.begin(), it.second.end(), []( const foliage_request_t *plant ) { return !plant->scattered; } );
		patch.fixed = scattered - it.second.begin();
		for( size_t i = patch.count; i > patch.fixed + 1; i-- )
			std::swap( it.second[i - 1], it.second[patch.fixed + size_t( R_FoliageRandom( seed ) * ( i - patch.fixed ))] );
		if( g_foliage.models[it.second[0]->model]->radius > FOLIAGE_SMALL_SIZE )
			patch.fixed = patch.count;
		ClearBounds( patch.mins, patch.maxs );

		for( const foliage_request_t *plant : it.second )
		{
			const foliage_model_t &model = *g_foliage.models[plant->model];
			const float reach = ( model.radius + model.center.Length2D( )) * plant->scale;
			const Vector center = plant->origin + Vector( 0.0f, 0.0f, model.center.z * plant->scale );
			AddPointToBounds( center - Vector( reach, reach, reach ), patch.mins, patch.maxs );
			AddPointToBounds( center + Vector( reach, reach, reach ), patch.mins, patch.maxs );

			patch.maxDist = Q_max( patch.maxDist, model.radius * plant->scale * FOLIAGE_VANISH_DIST );

			foliage_plant_t out = {};
			out.model = plant->model;
			out.noshadow = plant->noshadow;
			out.instance.origin = plant->origin;
			out.instance.scale = plant->scale;
			out.instance.yaw[0] = cos( DEG2RAD( plant->yaw ));
			out.instance.yaw[1] = sin( DEG2RAD( plant->yaw ));
			out.instance.phase = ( plant->origin.x + plant->origin.y ) * 0.004f;	// the wind comes in waves
			g_foliage.plants.push_back( out );
		}
		g_foliage.patches.push_back( patch );
	}
	g_foliage.visible.assign( g_foliage.patches.size(), 1 );
	g_foliage.viewCell = 0;
	g_foliage.light = true;

	const std::chrono::duration<double, std::milli> time = std::chrono::steady_clock::now() - start;
	ALERT( at_console, "foliage: %i plants, %i models, %.0f ms\n", (int)g_foliage.plants.size(), (int)g_foliage.models.size(), time.count( ));
}

/*
==============================================================================

 DRAWING

==============================================================================
*/
static float R_FoliageDistance( const foliage_patch_t &patch )
{
	Vector nearest;
	for( int i = 0; i < 3; i++ )
		nearest[i] = bound( patch.mins[i], tr.cached_vieworigin[i], patch.maxs[i] );
	return VectorDistance( nearest, tr.cached_vieworigin );
}

static bool R_FoliageShadowsAllowed( void )
{
	return CVAR_TO_BOOL( r_foliage ) && r_foliage_shadows->value > 0.0f;
}

static void R_ClearFoliageBatches( void )
{
	for( auto &model : g_foliage.models )
	{
		for( auto &lod : model->batches )
		{
			lod[0].clear();
			lod[1].clear();
		}
	}
}

static void R_AddFoliagePlant( const foliage_plant_t &plant, int lod, float fade )
{
	auto &batch = g_foliage.models[plant.model]->batches[lod][fade != 1.0f];
	batch.push_back( plant.instance );
	batch.back().fade = fade;
}

// chooses the level of detail, returns false if nothing is visible
static bool R_CollectFoliage( const CFrustum &frustum, const CDynLight *pl )
{
	const bool nocull = CVAR_TO_BOOL( r_nocull );
	const float limit = g_foliage.maxDist > 0.0f ? g_foliage.maxDist : 1000000.0f;
	const bool pxwm = Pxwm_IsWorldLoaded();
	bool found = false;

	if( pxwm )
	{
		const uint64_t cell = Pxwm_CameraCell();
		if( cell != g_foliage.viewCell )
		{
			g_foliage.viewCell = cell;
			Pxwm_CullBoxes( &g_foliage.patches[0].mins, &g_foliage.patches[0].maxs, sizeof( foliage_patch_t ),
				g_foliage.visible.size(), g_foliage.visible.data( ));
		}
	}

	R_ClearFoliageBatches();
	for( size_t n = 0; n < g_foliage.patches.size(); n++ )
	{
		const foliage_patch_t &patch = g_foliage.patches[n];
		if( !g_foliage.visible[n] )
			continue;
		if( !nocull && frustum.CullBoxFast( patch.mins, patch.maxs ))
			continue;
		if( R_FoliageDistance( patch ) >= Q_min( limit, patch.maxDist / g_foliage.lodScale ))
			continue;
		if( !pxwm && !nocull && !Mod_BoxVisible( patch.mins, patch.maxs, RI->view.pvsarray ))
			continue;

		const uint32_t count = patch.fixed + uint32_t(( patch.count - patch.fixed ) * bound( 0.0f, r_foliage_density->value, 1.0f ));
		for( uint32_t i = patch.first; i < patch.first + count; i++ )
		{
			const foliage_plant_t &plant = g_foliage.plants[i];
			const foliage_model_t &model = *g_foliage.models[plant.model];
			const float scale = plant.instance.scale;
			const float radius = ( model.radius + model.center.Length2D( )) * scale;
			const Vector center = plant.instance.origin + Vector( 0.0f, 0.0f, model.center.z * scale );

			if( !nocull && frustum.CullSphere( center, radius ))
				continue;
			if( pl && pl->type != LIGHT_DIRECTIONAL && ( center - pl->origin ).LengthSqr() > ( radius + pl->radius ) * ( radius + pl->radius ))
				continue;

			const float dist = VectorDistance( center, tr.cached_vieworigin );
			const float maxDist = Q_min( limit, model.radius * scale * FOLIAGE_VANISH_DIST / g_foliage.lodScale );
			if( dist >= maxDist )
				continue;

			const int last = model.lods.size() - 1;
			const float level = last * dist * g_foliage.lodScale / ( model.radius * scale * FOLIAGE_LOD_DIST );
			const int lod = Q_min( (int)level, last );
			const float blend = lod < last ? ( level - ( lod + 1 - FOLIAGE_LOD_BLEND )) / FOLIAGE_LOD_BLEND : 0.0f;
			const float vanish = ( maxDist - dist ) / ( maxDist * 0.1f );

			found = true;
			if( vanish < 1.0f )
				R_AddFoliagePlant( plant, lod, Q_max( vanish, 0.001f ));
			else if( blend > 0.0f && blend < 1.0f )
			{
				R_AddFoliagePlant( plant, lod, -blend );
				R_AddFoliagePlant( plant, lod + 1, blend );
			}
			else R_AddFoliagePlant( plant, lod, 1.0f );
		}
	}
	return found;
}

static word R_FoliageShader( foliage_mesh_t &mesh, bool impostor, bool fade, int pass )
{
	shader_t &shader = mesh.shaders[pass][fade];
	if( shader.IsValid( ))
		return shader.GetHandle();

	const char *name = "forward/light_foliage";
	char options[MAX_OPTIONS_LENGTH] = "";

	if( mesh.masked )
		GL_AddShaderDirective( options, "FOLIAGE_MASKED" );
	if( impostor )
		GL_AddShaderDirective( options, "FOLIAGE_IMPOSTOR" );
	if( fade )
		GL_AddShaderDirective( options, "FOLIAGE_FADE" );

	switch( pass )
	{
	case PASS_SCENE:
		name = "forward/scene_foliage";
		if( R_FullBright( ))
			GL_AddShaderDirective( options, "LIGHTING_FULLBRIGHT" );
		break;
	case PASS_DEPTH:
		name = "forward/depth_foliage";
		GL_AddShaderDirective( options, "FOLIAGE_SHADOW" );
		break;
	case PASS_SPOT:
		GL_AddShaderDirective( options, "LIGHT_SPOT" );
		break;
	case PASS_OMNI:
		GL_AddShaderDirective( options, "LIGHT_OMNI" );
		break;
	case PASS_PROJ:
		GL_AddShaderDirective( options, "LIGHT_PROJ" );
		break;
	}
	if( pass >= PASS_SPOT && CVAR_TO_BOOL( r_shadows ) && !FBitSet( RI->currentlight->flags, DLF_NOSHADOWS ))
		GL_AddShaderDirective( options, "APPLY_SHADOW" );
	if( pass != PASS_DEPTH && r_lightmap->value == 1.0f )
		GL_AddShaderDirective( options, "LIGHTMAP_DEBUG" );

	if( pass != PASS_DEPTH && R_HasWeatherSurfaces( ))
		GL_AddShaderDirective( options, "APPLY_WEATHER" );

	if( pass != PASS_DEPTH && tr.fogEnabled && !RP_CUBEPASS( ))
		GL_AddShaderDirective( options, "APPLY_FOG_EXP" );
	const word handle = GL_FindUberShader( name, options );
	if( handle )
		shader.SetShader( handle );
	return handle;
}

static void R_SetFoliageUniforms( word program, const foliage_mesh_t &mesh )
{
	GL_BindShader( &glsl_programs[program] );
	glsl_program_t *shader = RI->currentshader;
	if( !shader )
		return;

	for( int i = 0; i < shader->numUniforms; i++ )
	{
		uniform_t *u = &shader->uniforms[i];
		if( u->type == UT_COLORMAP )
			u->SetValue( mesh.diffuse.ToInt( ));
		else if( u->type == UT_NORMALMAP )
			u->SetValue( mesh.normals.ToInt( ));
		else if( u->type == UT_BRDFAPPROXMAP )
			u->SetValue( tr.whiteTexture.ToInt( ));	// declared by lightmodel.h, but not used
		else if( !R_SetSceneUniform( u ))
			ALERT( at_error, "%s: unhandled uniform %s\n", shader->name, u->name );
	}
}

static void R_SetFoliageInstances( size_t offset )
{
	static const struct { int attrib, size; size_t offset; } layout[] =
	{
		{ ATTR_INDEX_LIGHT_NUMS0, 4, offsetof( foliage_instance_t, origin ) },
		{ ATTR_INDEX_LIGHT_NUMS1, 4, offsetof( foliage_instance_t, yaw ) },
		{ ATTR_INDEX_TANGENT, 3, offsetof( foliage_instance_t, ambientUp ) },
		{ ATTR_INDEX_BINORMAL, 3, offsetof( foliage_instance_t, ambientDown ) },
		{ ATTR_INDEX_LIGHT_COLOR, 3, offsetof( foliage_instance_t, direct ) },
		{ ATTR_INDEX_LIGHT_VECS, 3, offsetof( foliage_instance_t, lightDir ) },
	};

	for( const auto &attr : layout )
	{
		pglVertexAttribPointerARB( attr.attrib, attr.size, GL_FLOAT, GL_FALSE, sizeof( foliage_instance_t ), (const void *)( offset + attr.offset ));
		pglEnableVertexAttribArrayARB( attr.attrib );
		pglVertexAttribDivisor( attr.attrib, 1 );
	}
}

static void R_DrawFoliageBatches( int pass )
{
	static std::vector<foliage_instance_t> all;

	all.clear();
	for( const auto &model : g_foliage.models )
	{
		for( const auto &lod : model->batches )
		{
			for( const auto &batch : lod )
				all.insert( all.end(), batch.begin(), batch.end( ));
		}
	}
	if( all.empty( ))
		return;

	// a new buffer each time, the graphics card may still read the last one
	pglBindVertexArray( GL_FALSE );
	pglBindBufferARB( GL_ARRAY_BUFFER_ARB, g_foliage.instanceBuffer );
	pglBufferDataARB( GL_ARRAY_BUFFER_ARB, all.size() * sizeof( foliage_instance_t ), all.data(), GL_STREAM_DRAW_ARB );

	size_t first = 0;
	for( const auto &model : g_foliage.models )
	{
		for( size_t lod = 0; lod < model->lods.size(); lod++ )
		{
			const bool impostor = model->impostor[0].Initialized() && lod + 1 == model->lods.size();
			for( int fade = 0; fade < 2; fade++ )
			{
				const size_t count = model->batches[lod][fade].size();
				if( !count )
					continue;

				pglBindVertexArray( model->vao );
				pglBindBufferARB( GL_ARRAY_BUFFER_ARB, g_foliage.instanceBuffer );
				R_SetFoliageInstances( first * sizeof( foliage_instance_t ));
				first += count;

				for( foliage_mesh_t &mesh : model->lods[lod] )
				{
					const word program = R_FoliageShader( mesh, impostor, fade != 0, pass );
					if( !program )
						continue;
					R_SetFoliageUniforms( program, mesh );
					GL_Cull(( mesh.masked || mesh.twosided ) ? GL_NONE : GL_FRONT );
					pglDrawElementsInstanced( GL_TRIANGLES, mesh.numIndices, GL_UNSIGNED_INT,
						(const void *)( mesh.firstIndex * sizeof( uint32_t )), count );
					r_stats.c_total_tris += mesh.numIndices / 3 * count;
					r_stats.num_flushes_total++;
				}
			}
		}
	}

	pglBindVertexArray( GL_FALSE );
	pglBindBufferARB( GL_ARRAY_BUFFER_ARB, 0 );
	GL_Cull( GL_FRONT );
}

void R_RenderFoliage( void )
{
	if( g_foliage.plants.empty() || !CVAR_TO_BOOL( r_foliage ) || FBitSet( RI->params, RP_NOGRASS|RP_SKYVIEW ))
		return;

	ZoneScoped;
	CGpuTimerScope gpuTimer( "foliage" );
	GL_DEBUG_SCOPE();

	if( !R_CollectFoliage( RI->view.frustum, nullptr ))
		return;

	GL_AlphaTest( GL_FALSE );
	GL_DepthMask( GL_TRUE );
	GL_Blend( GL_FALSE );
	GL_DepthRange( gldepthmin, gldepthmax );
	GL_ClipPlane( true );
	R_DrawFoliageBatches( PASS_SCENE );
}

void R_DrawLightForFoliage( CDynLight *pl )
{
	if( g_foliage.plants.empty() || !CVAR_TO_BOOL( r_foliage ) || FBitSet( RI->params, RP_NOGRASS|RP_SKYVIEW ))
		return;
	if( !R_CollectFoliage( RI->view.frustum, pl ))
		return;

	// outside of the light, but in the view
	if( pl->type == LIGHT_SPOT && !CVAR_TO_BOOL( r_nocull ))
	{
		for( auto &model : g_foliage.models )
		{
			for( auto &lod : model->batches )
			{
				for( auto &batch : lod )
				{
					batch.erase( std::remove_if( batch.begin(), batch.end(), [&]( const foliage_instance_t &plant )
					{
						const Vector center = plant.origin + Vector( 0.0f, 0.0f, model->center.z * plant.scale );
						return pl->frustum.CullSphere( center, ( model->radius + model->center.Length2D( )) * plant.scale );
					} ), batch.end( ));
				}
			}
		}
	}

	pglBlendFunc( GL_ONE, GL_ONE );
	GL_AlphaTest( GL_FALSE );
	R_DrawFoliageBatches( pl->type == LIGHT_SPOT ? PASS_SPOT : pl->type == LIGHT_OMNI ? PASS_OMNI : PASS_PROJ );
}

/*
================
R_RenderShadowFoliage

Always uses the coarsest mesh. What casts a shadow of a spot or omni light
must not depend on the viewer, because those shadow maps are kept.
================
*/
void R_RenderShadowFoliage( void )
{
	if( g_foliage.plants.empty() || !R_FoliageShadowsAllowed( ))
		return;

	const bool sun = RI->currentlight->type == LIGHT_DIRECTIONAL;
	const bool nocull = CVAR_TO_BOOL( r_nocull );
	const CFrustum &frustum = RI->view.frustum;

	R_ClearFoliageBatches();
	for( const foliage_patch_t &patch : g_foliage.patches )
	{
		if( sun && R_FoliageDistance( patch ) > r_foliage_shadows->value )
			continue;
		if( !nocull && frustum.CullBoxFast( patch.mins, patch.maxs ))
			continue;

		for( uint32_t i = patch.first; i < patch.first + patch.count; i++ )
		{
			const foliage_plant_t &plant = g_foliage.plants[i];
			const foliage_model_t &model = *g_foliage.models[plant.model];
			const float scale = plant.instance.scale;
			const Vector center = plant.instance.origin + Vector( 0.0f, 0.0f, model.center.z * scale );

			if( plant.noshadow || model.radius * scale < FOLIAGE_SHADOW_SIZE || ( sun && VectorDistance( center, tr.cached_vieworigin ) > r_foliage_shadows->value ))
				continue;
			if( !nocull && frustum.CullSphere( center, ( model.radius + model.center.Length2D( )) * scale ))
				continue;
			R_AddFoliagePlant( plant, model.lods.size() - ( model.impostor[0].Initialized() ? 2 : 1 ), 1.0f );
		}
	}
	R_DrawFoliageBatches( PASS_DEPTH );
}

void R_FoliageCasterBounds( const CFrustum &frustum, bool nocull, std::vector<Vector> &bounds )
{
	bounds.clear();
	if( !R_FoliageShadowsAllowed( ))
		return;

	for( const foliage_patch_t &patch : g_foliage.patches )
	{
		if( R_FoliageDistance( patch ) > r_foliage_shadows->value || ( !nocull && frustum.CullBoxFast( patch.mins, patch.maxs )))
			continue;
		bounds.push_back( patch.mins );
		bounds.push_back( patch.maxs );
	}
}

void R_FoliageSetupFrame( float fov_x )
{
	if( FBitSet( r_foliage_profile->flags, FCVAR_CHANGED ))
	{
		ClearBits( r_foliage_profile->flags, FCVAR_CHANGED );
		g_foliage.place = true;
	}
	if( g_foliage.place )
	{
		g_foliage.place = false;
		if( GL_Support( R_INSTANCED_ARRAYS ))
			R_PlaceFoliage();
	}
	if( g_foliage.plants.empty( ))
		return;
	if( g_foliage.light )
	{
		g_foliage.light = false;
		R_ReadFoliageLight();
	}

	g_foliage.maxDist = Q_max( 0.0f, r_foliage_dist->value );
	// zooming in brings the plants nearer
	g_foliage.lodScale = tan( DEG2RAD( bound( 1.0f, fov_x, 170.0f )) * 0.5f ) / Q_max( 0.05f, r_foliage_lod->value );
}

void R_FoliageNewMap( void )
{
	g_foliage.place = true;
}

void R_FoliageUpdateLight( void )
{
	g_foliage.light = true;
}

void R_FoliageInit( void )
{
	ADD_COMMAND( "r_foliage_reload", R_FoliageNewMap );
	if( GL_Support( R_INSTANCED_ARRAYS ))
		pglGenBuffersARB( 1, &g_foliage.instanceBuffer );
}

void R_FoliageShutdown( void )
{
	R_FreeFoliage();
	if( g_foliage.instanceBuffer )
		pglDeleteBuffersARB( 1, &g_foliage.instanceBuffer );
	g_foliage.instanceBuffer = 0;
}
