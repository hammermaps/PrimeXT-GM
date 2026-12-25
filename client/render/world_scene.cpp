/*
world_scene.cpp - shared world surface shader resolver and uniform binder
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later

Extracted from gl_world_new.cpp (Mod_ShaderSceneForward / R_SetSurfaceUniforms)
so that the BSP30 and PXWM world adapters use one directive resolver, one
uniform binder and one set of render states. See world_scene.h for the data
contract. Format checks stay in the loaders.
*/

#include "gl_common.h"
#include "gl_local.h"
#include "gl_lightgroup.h"
#include "gl_world.h"
#include "gl_shader.h"
#include "gl_cvars.h"
#include "gl_pxwm.h"
#include "gl_debug_scope.h"
#include "world_scene.h"
#include "gl_weather_surface.h"
#include "worldformat/pxwm.h"

#include <cmath>
#include <cstring>

cl_entity_t *R_WorldEntity( void )
{
	static cl_entity_t empty;
	cl_entity_t *world = GET_ENTITY( 0 );

	return world ? world : &empty;
}

/*
=================
World_SurfaceEntity

owner entity of a world surface (world entity when unset)
=================
*/
cl_entity_t *World_SurfaceEntity( const world_surface_t &surface )
{
	if( surface.entity )
		return surface.entity;
	return R_WorldEntity();
}

static bool UseWeatherSurface( const world_surface_t &surface )
{
	return R_HasWeatherSurfaces() && !RP_CUBEPASS() && !surface.subview
		&& !FBitSet( surface.surfflags, SURF_SCREEN|SURF_PORTAL|SURF_MOVIE ) && !FBitSet( surface.material->flags, BRUSH_LIQUID );
}

/*
=================
World_ResolveForwardShader

shared forward-shader resolver: turns the normalized surface/material state
into shader directives. Must stay free of BSP30/PXWM checks.
=================
*/
world_shader_result_t World_ResolveForwardShader( const world_surface_t &surface )
{
	world_shader_result_t result;
	char glname[64];
	char options[MAX_OPTIONS_LENGTH];

	// sky faces are drawn by the skybox pass, not by the surface list
	if( FBitSet( surface.surfflags, SURF_DRAWSKY ))
		return result;

	material_t *mat = surface.material;
	if( !mat || !mat->impl )
		return result;

	cl_entity_t *e = World_SurfaceEntity( surface );

	bool surf_monitor = FBitSet( surface.surfflags, SURF_SCREEN );
	bool surf_portal = FBitSet( surface.surfflags, SURF_PORTAL );
	bool surf_movie = FBitSet( surface.surfflags, SURF_MOVIE );
	bool mirror = surface.subview && !surf_monitor && !surf_portal && !surf_movie;

	Q_strncpy( glname, "forward/scene_bmodel", sizeof( glname ));
	memset( options, 0, sizeof( options ));

	const terrain_t *landscape = surface.terrain;
	bool shader_use_screencopy = false;
	bool shader_additive = false;
	bool using_cubemaps = false;
	bool using_normalmap = false;
	bool fullbright = false;
	bool cubemaps_available = ( world->num_cubemaps > 0 ) && CVAR_TO_BOOL( r_cubemap );
	bool using_refractions = mat->impl->refractScale > 0.0f;
	bool using_aberrations = mat->impl->aberrationScale > 0.0f;
	bool surf_transparent = false;
	const int rendermode = e ? e->curstate.rendermode : kRenderNormal;
	const int iuser1 = e ? e->curstate.iuser1 : 0;

	if(( FBitSet( mat->flags, BRUSH_FULLBRIGHT ) || R_FullBright() || mirror ) && !FBitSet( mat->flags, BRUSH_LIQUID ))
		fullbright = true;

	if( rendermode == kRenderTransAdd )
	{
		shader_additive = true;
		fullbright = true;
	}

	if( fullbright )
	{
		GL_AddShaderDirective( options, "LIGHTING_FULLBRIGHT" );
	}
	else
	{
		// process lightstyles
		if( surface.hdr_lightmap )
			GL_AddShaderDirective( options, "HDR_LIGHTMAP" );
		for( int i = 0; i < MAXLIGHTMAPS && surface.styles[i] != LS_NONE; i++ )
		{
			if( !R_UseSkyLightstyle( surface.styles[i] ))
				continue; // skip the sunlight due realtime sun is enabled
			GL_AddShaderDirective( options, va( "APPLY_STYLE%i", i ));
		}
		if( R_PerDrawLightstyles( surface.styles ))
			GL_AddShaderDirective( options, "PER_DRAW_LIGHTSTYLES" );

		if( CVAR_TO_BOOL( cv_brdf ))
		{
			GL_AddShaderDirective( options, "APPLY_PBS" );
			using_cubemaps = true;
		}

		// NOTE: deluxemap and normalmap are separate because some modes may using
		// normalmap directly e.g. for mirror distorsion
		if( surface.has_deluxemap )
			GL_AddShaderDirective( options, "HAS_DELUXEMAP" );

		// normal maps, parallax and cubemap reflections all need the vertex
		// tangents, with or without a deluxemap (PXWM has none)
		GL_AddShaderDirective( options, "COMPUTE_TBN" );

		if( r_lightmap->value > 0.0f && r_lightmap->value <= 2.0f )
		{
			if( r_lightmap->value == 1.0f && worldmodel && worldmodel->lightdata )
				GL_AddShaderDirective( options, "LIGHTMAP_DEBUG" );
			else if( r_lightmap->value == 2.0f && FBitSet( world->features, WORLD_HAS_DELUXEMAP ))
				GL_AddShaderDirective( options, "LIGHTVEC_DEBUG" );
		}

		if( !RP_CUBEPASS() && ( CVAR_TO_BOOL( cv_specular ) && FBitSet( mat->flags, BRUSH_HAS_SPECULAR )))
			GL_AddShaderDirective( options, "HAS_GLOSSMAP" );

		if( FBitSet( mat->flags, BRUSH_HAS_LUMA ))
			GL_AddShaderDirective( options, "HAS_LUMA" );
	}

	if( surf_monitor )
	{
		GL_AddShaderDirective( options, "MONITOR_BRUSH" );
		if( FBitSet( iuser1, CF_MONOCHROME ))
			GL_AddShaderDirective( options, "MONOCHROME" );
	}
	else if( surf_movie )
	{
		if( FBitSet( iuser1, CF_MONOCHROME ))
			GL_AddShaderDirective( options, "MONOCHROME" );
	}

	if( FBitSet( mat->flags, BRUSH_MULTI_LAYERS ) && landscape )
	{
		GL_AddShaderDirective( options, va( "TERRAIN_NUM_LAYERS %i", landscape->numLayers ));
		GL_AddShaderDirective( options, "APPLY_TERRAIN" );

		if( landscape->indexmap.gl_diffuse_id.Initialized() && CVAR_TO_BOOL( r_detailtextures ))
			GL_AddShaderDirective( options, "HAS_DETAIL" );
	}
	else
	{
		if( FBitSet( mat->flags, BRUSH_HAS_DETAIL ) && CVAR_TO_BOOL( r_detailtextures ))
			GL_AddShaderDirective( options, "HAS_DETAIL" );
	}

	if( !RP_CUBEPASS() && ( FBitSet( mat->flags, BRUSH_HAS_BUMP ) && ( CVAR_TO_BOOL( cv_bump ) || FBitSet( mat->flags, BRUSH_LIQUID ))))
	{
		// FIXME: all the waternormals should be encoded as first frame
		if( FBitSet( mat->flags, BRUSH_LIQUID ))
		{
			if( tr.waterTextures.Count() > 0 )
				GL_EncodeNormal( options, tr.waterTextures[0] );
		}
		else GL_EncodeNormal( options, mat->impl->gl_normalmap_id );

		GL_AddShaderDirective( options, "HAS_NORMALMAP" );
		using_normalmap = true;
	}

	if( FBitSet( mat->flags, BRUSH_HAS_HEIGHTMAP ) && mat->impl->reliefScale > 0.0f )
	{
		if(( mat->impl->gl_heightmap_id != tr.blackTexture ) && ( cv_parallax->value > 0.0f ))
		{
			if( cv_parallax->value == 1.0f )
				GL_AddShaderDirective( options, "PARALLAX_SIMPLE" );
			else if( cv_parallax->value >= 2.0f )
				GL_AddShaderDirective( options, "PARALLAX_OCCLUSION" );
		}
	}

	if( !fullbright && UseWeatherSurface( surface ))
	{
		GL_AddShaderDirective( options, "APPLY_WEATHER" );
		if( R_SkyCube().Initialized( ))
			GL_AddShaderDirective( options, "WEATHER_SKY" );
	}

	// and finally select the render-mode
	if( FBitSet( mat->flags, BRUSH_LIQUID ))
	{
		surf_transparent = true; // obviously, liquids always transparent
		GL_AddShaderDirective( options, "LIQUID_SURFACE" );
		if( tr.waterlevel >= 3 )
			GL_AddShaderDirective( options, "LIQUID_UNDERWATER" );

		// apply cubemap reflections for water
		if( cubemaps_available && !RP_CUBEPASS() )
		{
			GL_AddShaderDirective( options, "REFLECTION_CUBEMAP" );
			using_cubemaps = true;
		}
	}
	else if( cubemaps_available && ( mat->impl->reflectScale > 0.0f ) && !RP_CUBEPASS( ))
	{
		if( !FBitSet( mat->flags, BRUSH_REFLECT ))
		{
			GL_AddShaderDirective( options, "REFLECTION_CUBEMAP" );
			using_cubemaps = true;
		}
	}

	if( using_aberrations || using_refractions )
		shader_use_screencopy = true;

	if( FBitSet( mat->flags, BRUSH_TRANSPARENT ) || rendermode == kRenderTransTexture )
	{
		// don't need alpha blending when using screen copy
		if( rendermode == kRenderTransTexture && !shader_use_screencopy )
		{
			GL_AddShaderDirective( options, "ALPHA_BLENDING" );
		}
		else if( rendermode == kRenderTransAlpha )
		{
			// case when using textures with prefix '{'
			if( GL_UsingAlphaToCoverage() && GL_Support( R_A2C_DITHER_CONTROL ))
			{
				// enable macro only when we're disabled dithering for A2C
				GL_AddShaderDirective( options, "ALPHA_TO_COVERAGE" );
			}
		}
		surf_transparent = true;
	}

	if( shader_use_screencopy && surf_transparent )
		GL_AddShaderDirective( options, "USING_SCREENCOPY" );

	if( mirror )
	{
		GL_AddShaderDirective( options, "PLANAR_REFLECTION" );
	}
	else if( surf_portal )
	{
		GL_AddShaderDirective( options, "PORTAL_SURFACE" );
	}

	if( using_normalmap && surf_transparent )
	{
		if( using_refractions )
			GL_AddShaderDirective( options, "APPLY_REFRACTION" );
		if( using_aberrations )
			GL_AddShaderDirective( options, "APPLY_ABERRATION" );
	}

	if( tr.fogEnabled && !RP_CUBEPASS() )
		GL_AddShaderDirective( options, "APPLY_FOG_EXP" );

	word shaderNum = GL_FindUberShader( glname, options );

	if( !shaderNum )
	{
		tr.fClearScreen = true; // to avoid ugly blur
		return result;
	}

	if( shader_use_screencopy )
	{
		GL_AddShaderFeature( shaderNum, SHADER_USE_SCREENCOPY );
		result.use_screencopy = true;
	}
	if( shader_additive )
	{
		GL_AddShaderFeature( shaderNum, SHADER_ADDITIVE );
		result.additive = true;
	}
	if( using_cubemaps )
	{
		GL_AddShaderFeature( shaderNum, SHADER_USE_CUBEMAPS );
		result.use_cubemaps = true;
	}

	result.program = shaderNum;
	return result;
}

/*
=================
World_BindSurfaceUniforms

shared uniform/state binder: binds the program, applies cull/alpha-test state
and sets every uniform the resolved uber shader declares.
=================
*/
void World_BindSurfaceUniforms( word hProgram, const world_surface_t &surface, bool force )
{
	ZoneScoped;

	if( !hProgram || hProgram >= word( num_glsl_programs ))
		return;

	// force to bind new shader
	if( force || ( RI->currentshader != &glsl_programs[hProgram] ))
		GL_BindShader( &glsl_programs[hProgram] );

	material_t *mat = surface.material;
	if( !mat || !mat->impl )
		return;

	glsl_program_t *shader = RI->currentshader;
	if( !shader )
		return; // it could not be compiled
	// An active light pass (RI->currentlight) always wins over the optional
	// forward-light fallback carried by the surface state.
	CDynLight *pl = RI->currentlight ? RI->currentlight : surface.light; // may be NULL
	cl_entity_t *e = World_SurfaceEntity( surface );
	const int rendermode = e ? e->curstate.rendermode : kRenderNormal;

	GLfloat viewMatrix[16];
	Vector4D lightstyles, lightdir;
	float r, g, b, a, *v;
	int map;

	if( !FBitSet( RI->params, RP_SHADOWVIEW ))
	{
		GL_DepthRange( gldepthmin, gldepthmax );
		GL_ClipPlane( true );

		if( tr.waterlevel >= 3 && RP_NORMALPASS() && FBitSet( surface.surfflags, SURF_DRAWTURB ))
			GL_Cull( GL_BACK );
		else GL_Cull( GL_FRONT );
	}

	if( FBitSet( mat->flags, BRUSH_TRANSPARENT|BRUSH_HAS_ALPHA ))
		GL_AlphaTest( GL_TRUE );
	else
		GL_AlphaTest( GL_FALSE );

	tr.modelorg = surface.model_origin;

	mcubemap_t *cube0 = surface.cubemap[0] ? surface.cubemap[0] : &world->defaultCubemap;
	mcubemap_t *cube1 = surface.cubemap[1] ? surface.cubemap[1] : &world->defaultCubemap;

	// setup specified uniforms (and texture bindings)
	for( int i = 0; i < shader->numUniforms; i++ )
	{
		uniform_t *u = &shader->uniforms[i];

		if( R_SetLightGroupUniform( u ))
			continue;

		switch( u->type )
		{
		case UT_COLORMAP:
			if( surface.subview && surface.subview_texture.Initialized())
				u->SetValue( surface.subview_texture.ToInt() );
			else if( FBitSet( surface.surfflags, SURF_MOVIE ) && e && e->curstate.body && surface.cin_texturenum > 0 )
				u->SetValue( tr.cinTextures[surface.cin_texturenum-1].ToInt() );
			else u->SetValue( surface.diffuse.Initialized() ? surface.diffuse.ToInt() : mat->impl->gl_diffuse_id.ToInt() );
			break;
		case UT_NORMALMAP:
			if( FBitSet( mat->flags, BRUSH_LIQUID ) && tr.waterTextures.Count() > 0 )
				u->SetValue( tr.waterTextures[(int)( tr.time * WATER_ANIMTIME ) % tr.waterTextures.Count()].ToInt());
			else u->SetValue( surface.normalmap.Initialized() ? surface.normalmap.ToInt() : mat->impl->gl_normalmap_id.ToInt() );
			break;
		case UT_GLOSSMAP:
			u->SetValue( surface.glossmap.Initialized() ? surface.glossmap.ToInt() : mat->impl->gl_specular_id.ToInt() );
			break;
		case UT_DETAILMAP:
			if( surface.terrain && surface.terrain->indexmap.gl_diffuse_id.Initialized() )
				u->SetValue( surface.terrain->indexmap.gl_diffuse_id.ToInt() );
			else u->SetValue( surface.detailmap.Initialized() ? surface.detailmap.ToInt() : mat->impl->gl_detailmap_id.ToInt() );
			break;
		case UT_PROJECTMAP:
			if( pl && pl->type == LIGHT_SPOT )
				u->SetValue( pl->spotlightTexture.ToInt() );
			else u->SetValue( tr.whiteTexture.ToInt() );
			break;
		case UT_SHADOWMAP:
		case UT_SHADOWMAP0:
			if( pl ) u->SetValue( pl->shadowTexture[0].ToInt() );
			else u->SetValue( tr.depthTexture.ToInt() );
			break;
		case UT_SHADOWMAP1:
			if( pl ) u->SetValue( pl->shadowTexture[1].ToInt() );
			else u->SetValue( tr.depthTexture.ToInt() );
			break;
		case UT_SHADOWMAP2:
			if( pl ) u->SetValue( pl->shadowTexture[2].ToInt() );
			else u->SetValue( tr.depthTexture.ToInt() );
			break;
		case UT_SHADOWMAP3:
			if( pl ) u->SetValue( pl->shadowTexture[3].ToInt() );
			else u->SetValue( tr.depthTexture.ToInt() );
			break;
		case UT_LIGHTMAP:
			if( R_FullBright()) u->SetValue( tr.grayTexture.ToInt() );
			else u->SetValue( surface.lightmap.Initialized() ? surface.lightmap.ToInt() : tr.grayTexture.ToInt() );
			break;
		case UT_DELUXEMAP:
			if( R_FullBright()) u->SetValue( tr.deluxemapTexture.ToInt() );
			else u->SetValue( surface.deluxemap.Initialized() ? surface.deluxemap.ToInt() : tr.deluxemapTexture.ToInt() );
			break;
		case UT_DECALMAP:
			// unacceptable for brushmodels
			u->SetValue( tr.whiteTexture.ToInt() );
			break;
		case UT_SCREENMAP:
			u->SetValue( tr.screen_color.ToInt() );
			break;
		case UT_DEPTHMAP:
			u->SetValue( tr.screen_depth.ToInt() );
			break;
		case UT_ENVMAP0:
		case UT_ENVMAP:
			if( !RP_CUBEPASS() && surface.cubemap[0] != NULL )
				u->SetValue( surface.cubemap[0]->texture.ToInt());
			else
				u->SetValue( world->defaultCubemap.texture.ToInt());
			break;
		case UT_ENVMAP1:
			if( !RP_CUBEPASS() && surface.cubemap[1] != NULL )
				u->SetValue( surface.cubemap[1]->texture.ToInt());
			else
				u->SetValue( world->defaultCubemap.texture.ToInt());
			break;
		case UT_SPECULARMAPIBL0:
			if( !RP_CUBEPASS() && surface.cubemap[0] != NULL )
				u->SetValue( surface.cubemap[0]->textureSpecularIBL.ToInt());
			else
				u->SetValue( world->defaultCubemap.textureSpecularIBL.ToInt());
			break;
		case UT_SPECULARMAPIBL1:
			if( !RP_CUBEPASS() && surface.cubemap[1] != NULL )
				u->SetValue( surface.cubemap[1]->textureSpecularIBL.ToInt());
			else
				u->SetValue( world->defaultCubemap.textureSpecularIBL.ToInt());
			break;
		case UT_BRDFAPPROXMAP:
			u->SetValue( tr.brdfApproxTexture.ToInt() );
			break;
		case UT_GLOWMAP:
			u->SetValue( surface.glowmap.Initialized() ? surface.glowmap.ToInt() : mat->impl->gl_glowmap_id.ToInt() );
			break;
		case UT_LAYERMAP:
			if( FBitSet( mat->flags, BRUSH_MULTI_LAYERS ) && surface.terrain )
				u->SetValue( surface.terrain->indexmap.gl_heightmap_id.ToInt() );
			else u->SetValue( tr.whiteTexture.ToInt() );
			break;
		case UT_HEIGHTMAP:
			u->SetValue( surface.heightmap.Initialized() ? surface.heightmap.ToInt() : mat->impl->gl_heightmap_id.ToInt() );
			break;
		case UT_RELIEFPARAMS:
		{
			TextureHandle hmap = surface.heightmap.Initialized() ? surface.heightmap : mat->impl->gl_heightmap_id;
			float width = hmap.GetWidth();
			float height = hmap.GetHeight();
			u->SetValue( width, height, mat->impl->reliefScale, cv_shadow_offset->value );
			break;
		}
		case UT_FITNORMALMAP:
			u->SetValue( tr.normalsFitting.ToInt() );
			break;
		case UT_MODELMATRIX:
			u->SetValue( surface.model_matrix ? surface.model_matrix : glState.identityMatrix );
			break;
		case UT_REFLECTMATRIX:
			if( surface.subview && surface.reflect_matrix )
				memcpy( viewMatrix, surface.reflect_matrix, sizeof( viewMatrix ));
			else memcpy( viewMatrix, glState.identityMatrix, sizeof( float ) * 16 );
			u->SetValue( &viewMatrix[0] );
			break;
		case UT_SCREENSIZEINV:
			u->SetValue( 1.0f / (float)glState.width, 1.0f / (float)glState.height );
			break;
		case UT_ZFAR:
			u->SetValue( -tr.farclip * 1.74f );
			break;
		case UT_LIGHTSTYLES:
			for( map = 0; map < MAXLIGHTMAPS; map++ )
			{
				if( surface.styles[map] != LS_NONE )
					lightstyles[map] = tr.lightstyle[surface.styles[map]];
				else lightstyles[map] = 0.0f;
			}
			u->SetValue( lightstyles.x, lightstyles.y, lightstyles.z, lightstyles.w );
			break;
		case UT_LIGHTSTYLEVALUES:
			u->SetValue( &tr.lightstyle[0], MAX_LIGHTSTYLES );
			break;
		case UT_REALTIME:
			u->SetValue( (float)tr.time );
			break;
		case UT_DETAILSCALE:
			u->SetValue( mat->impl->detailScale[0], mat->impl->detailScale[1] );
			break;
		case UT_FOGPARAMS:
			u->SetValue( tr.fogColor[0], tr.fogColor[1], tr.fogColor[2], tr.fogDensity );
			break;
		case UT_FOGRANGE:
			u->SetValue( tr.fogStart, tr.fogHeight );
			break;
		case UT_WEATHERMAP:
			u->SetValue( R_WeatherMap().ToInt() );
			break;
		case UT_WEATHERSKY:
			u->SetValue( R_SkyCube().Initialized() ? R_SkyCube().ToInt() : world->defaultCubemap.texture.ToInt() );
			break;
		case UT_WEATHERPARAMS:
		{
			const float *weather = R_WeatherSurfaceParams();
			u->SetValue( weather[0], weather[1], weather[2], weather[3] );
			break;
		}
		case UT_SHADOWPARMS:
			if( pl != NULL )
			{
				float shadowWidth = 1.0f / (float)pl->shadowTexture[0].GetWidth();
				float shadowHeight = 1.0f / (float)pl->shadowTexture[0].GetHeight();
				// depth scale and bias and shadowmap resolution
				u->SetValue( shadowWidth, shadowHeight, -pl->projectionMatrix[2][2], pl->projectionMatrix[3][2] );
			}
			else u->SetValue( 0.0f, 0.0f, 0.0f, 0.0f );
			break;
		case UT_TEXOFFSET:
			u->SetValue( surface.texofs[0], surface.texofs[1] );
			break;
		case UT_VIEWORIGIN:
			u->SetValue( GetVieworg().x, GetVieworg().y, GetVieworg().z );
			break;
		case UT_VIEWRIGHT:
			u->SetValue( GetVRight().x, GetVRight().y, GetVRight().z );
			break;
		case UT_RENDERCOLOR:
			if( !e || rendermode == kRenderNormal )
			{
				r = g = b = a = 1.0f;
			}
			else
			{
				int sum = ( e->curstate.rendercolor.r + e->curstate.rendercolor.g + e->curstate.rendercolor.b );

				if(( sum > 0 ) && !FBitSet( surface.surfflags, SURF_CONVEYOR ) && !FBitSet( mat->flags, BRUSH_CONVEYOR ))
				{
					r = e->curstate.rendercolor.r / 255.0f;
					g = e->curstate.rendercolor.g / 255.0f;
					b = e->curstate.rendercolor.b / 255.0f;
				}
				else
				{
					r = g = b = 1.0f;
				}

				if( rendermode != kRenderTransAlpha )
					a = e->curstate.renderamt / 255.0f;
				else a = 1.0f;
			}
			u->SetValue( r, g, b, a );
			break;
		case UT_LIQUIDCOLOR:
			{
				const byte *liquid = mat->impl->liquidColor;
				float opacity = Q_min( liquid[3] * ( 1.2f / 255.0f ), 0.85f );
				r = liquid[0] / 255.0f, g = liquid[1] / 255.0f, b = liquid[2] / 255.0f;
				// the colour of the entity is stronger than the one of the texture
				if( e && ( e->curstate.rendercolor.r || e->curstate.rendercolor.g || e->curstate.rendercolor.b )
					&& !FBitSet( mat->flags, BRUSH_CONVEYOR ))
				{
					r = e->curstate.rendercolor.r / 255.0f;
					g = e->curstate.rendercolor.g / 255.0f;
					b = e->curstate.rendercolor.b / 255.0f;
					if( !liquid[3] )
						opacity = 0.5f;
				}
				else if( !liquid[0] && !liquid[1] && !liquid[2] )
					opacity = 0.0f;	// the texture has no colour
				u->SetValue( r, g, b, opacity );
			}
			break;
		case UT_SMOOTHNESS:
			if( FBitSet( mat->flags, BRUSH_MULTI_LAYERS ) && surface.terrain )
			{
				terrain_t *terra = const_cast<terrain_t *>( surface.terrain );
				u->SetValue( &terra->layermap.smoothness[0], terra->numLayers );
			}
			else u->SetValue( mat->impl->smoothness );
			break;
		case UT_SHADOWMATRIX:
			if( pl ) u->SetValue( &pl->gl_shadowMatrix[0][0], MAX_SHADOWMAPS );
			break;
		case UT_SHADOWSPLITDIST:
			v = RI->view.parallelSplitDistances;
			u->SetValue( v[0], v[1], v[2], v[3] );
			break;
		case UT_TEXELSIZE:
			u->SetValue( 1.0f / (float)sunSize[0], 1.0f / (float)sunSize[1], 1.0f / (float)sunSize[2], 1.0f / (float)sunSize[3] );
			break;
		case UT_LIGHTGAMMA:
			u->SetValue( tr.light_gamma );
			break;
		case UT_HDRLIGHTMAPSCALE:
			u->SetValue( world->hdrLightmapScale );
			break;
		case UT_LIGHTDIR:
			if( pl )
			{
				if( pl->type == LIGHT_DIRECTIONAL ) lightdir = -tr.sky_normal;
				else lightdir = pl->frustum.GetPlane( FRUSTUM_FAR )->normal;
				u->SetValue( lightdir.x, lightdir.y, lightdir.z, pl->fov );
			}
			break;
		case UT_LIGHTDIFFUSE:
			if( pl )
			{
				const Vector color = pl->RenderColor();
				u->SetValue( color.x, color.y, color.z );
			}
			break;
		case UT_LIGHTORIGIN:
			if( pl ) u->SetValue( pl->origin.x, pl->origin.y, pl->origin.z, pl->ShaderRadius( ));
			break;
		case UT_LIGHTVIEWPROJMATRIX:
			if( pl )
			{
				GLfloat gl_lightViewProjMatrix[16];
				pl->lightviewProjMatrix.CopyToArray( gl_lightViewProjMatrix );
				u->SetValue( &gl_lightViewProjMatrix[0] );
			}
			break;
		case UT_AMBIENTFACTOR:
			if( pl && pl->type == LIGHT_DIRECTIONAL )
				u->SetValue( tr.sun_ambient );
			else u->SetValue( tr.ambientFactor );
			break;
		case UT_SUNREFRACT:
			u->SetValue( tr.sun_refract );
			break;
		case UT_LERPFACTOR:
			u->SetValue( surface.lerp_factor );
			break;
		case UT_REFRACTSCALE:
			u->SetValue( bound( 0.0f, mat->impl->refractScale, 1.0f ));
			break;
		case UT_REFLECTSCALE:
			u->SetValue( bound( 0.0f, mat->impl->reflectScale, 1.0f ));
			break;
		case UT_ABERRATIONSCALE:
			u->SetValue( bound( 0.0f, mat->impl->aberrationScale, 1.0f ));
			break;
		case UT_BOXMINS:
			if( world->num_cubemaps > 0 )
			{
				Vector mins[2];
				mins[0] = cube0->mins;
				mins[1] = cube1->mins;
				u->SetValue( &mins[0][0], 2 );
			}
			break;
		case UT_BOXMAXS:
			if( world->num_cubemaps > 0 )
			{
				Vector maxs[2];
				maxs[0] = cube0->maxs;
				maxs[1] = cube1->maxs;
				u->SetValue( &maxs[0][0], 2 );
			}
			break;
		case UT_CUBEORIGIN:
			if( world->num_cubemaps > 0 )
			{
				Vector origin[2];
				origin[0] = cube0->origin;
				origin[1] = cube1->origin;
				u->SetValue( &origin[0][0], 2 );
			}
			break;
		case UT_CUBEMIPCOUNT:
			if( world->num_cubemaps > 0 )
			{
				r = Q_max( 1, cube0->numMips - cv_cube_lod_bias->value );
				g = Q_max( 1, cube1->numMips - cv_cube_lod_bias->value );
				u->SetValue( r, g );
			}
			break;
		case UT_LIGHTNUMS0:
			u->SetValue( (float)( e ? e->lights[0] : 255 ), (float)( e ? e->lights[1] : 255 ),
				(float)( e ? e->lights[2] : 255 ), (float)( e ? e->lights[3] : 255 ));
			break;
		case UT_LIGHTNUMS1:
			u->SetValue( (float)( e ? e->lights[4] : 255 ), (float)( e ? e->lights[5] : 255 ),
				(float)( e ? e->lights[6] : 255 ), (float)( e ? e->lights[7] : 255 ));
			break;
		default:
			ALERT( at_error, "%s: unhandled uniform %s\n", RI->currentshader->name, u->name );
			break;
		}
	}
}

/*
=================
World_BeginOpaquePass / World_EndOpaquePass

state contract for the opaque world list (shared by BSP30 and PXWM):
no blending, depth writes on, hardware alpha-test threshold, front-face cull
(GoldSrc clockwise winding), seamless cubemaps. Callers bind their own VAO
between Begin and End.
=================
*/
void World_BeginOpaquePass( void )
{
	GL_DEBUG_SCOPE();
	GL_Blend( GL_FALSE );
	GL_AlphaTest( GL_FALSE );
	GL_DepthMask( GL_TRUE );
	pglAlphaFunc( GL_GREATER, 0.25f );

	if( GL_Support( R_SEAMLESS_CUBEMAP ))
		pglEnable( GL_TEXTURE_CUBE_MAP_SEAMLESS );

	GL_Cull( GL_FRONT );
}

void World_EndOpaquePass( void )
{
	if( GL_Support( R_SEAMLESS_CUBEMAP ))
		pglDisable( GL_TEXTURE_CUBE_MAP_SEAMLESS );

	GL_DepthRange( gldepthmin, gldepthmax );
	GL_CleanupDrawState();
	GL_AlphaTest( GL_FALSE );
	GL_ClipPlane( true );
	GL_Cull( GL_FRONT );
}

/*
=================
World_ApplyTranslucentState / World_EndTranslucentState

state contract for translucent/liquid surfaces after the surface uniforms are
bound: additive surfaces blend additively without depth writes, screencopy
surfaces replace the pixel (no blending), remaining surfaces alpha-blend with
depth writes. Same logic for the BSP30 trans list and PXWM liquid pass.
=================
*/
void World_ApplyTranslucentState( word hProgram )
{
	if( !hProgram || hProgram >= word( num_glsl_programs ))
		return;

	GL_AlphaTest( GL_FALSE );

	if( FBitSet( glsl_programs[hProgram].status, SHADER_ADDITIVE ))
	{
		GL_DepthMask( GL_FALSE );
		GL_Blend( GL_TRUE );
		pglBlendFunc( GL_SRC_ALPHA, GL_ONE );
	}
	else
	{
		pglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
		GL_DepthMask( GL_TRUE );

		if( ScreenCopyRequired( &glsl_programs[hProgram] ))
			GL_Blend( GL_FALSE );
		else GL_Blend( GL_TRUE );
	}
}

void World_EndTranslucentState( void )
{
	GL_DepthMask( GL_TRUE );
	GL_Blend( GL_FALSE );
	GL_ClipPlane( true );
	GL_Cull( GL_FRONT );
}

/*
=================
World_CaptureScreencopy

copy the current framebuffer (color and/or depth) into the screencopy targets
used by WATER/PLANAR_REFLECTION/portal shaders. Shared by the BSP30 trans list
(per-surface scissor rect) and PXWM (full-screen capture before its liquid pass).
Coordinates are framebuffer pixels with the GL origin at the bottom-left.
=================
*/
void World_CaptureScreencopy( int x, int y, int w, int h, bool copy_color, bool copy_depth )
{
	if( !tr.screen_color.Initialized() || w <= 0 || h <= 0 )
		return;
	if( !copy_color && !copy_depth )
		return;

	if( CVAR_TO_BOOL( gl_hdr ) && tr.screencopy_fbo )
	{
		GLenum filtering = GL_NEAREST;
		GLbitfield buffer_mask = 0;

		if( copy_color && copy_depth )
			buffer_mask = GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT;
		else if( copy_color )
		{
			buffer_mask = GL_COLOR_BUFFER_BIT;
			filtering = GL_LINEAR;
		}
		else if( copy_depth )
			buffer_mask = GL_DEPTH_BUFFER_BIT;

		pglBindFramebuffer( GL_READ_FRAMEBUFFER, glState.frameBuffer );
		pglBindFramebuffer( GL_DRAW_FRAMEBUFFER, tr.screencopy_fbo->id );
		pglBlitFramebuffer( x, y, x + w, y + h, x, y, x + w, y + h, buffer_mask, filtering );
		pglBindFramebuffer( GL_FRAMEBUFFER_EXT, glState.frameBuffer );
		return;
	}

	if( copy_color )
	{
		GL_Bind( GL_TEXTURE0, tr.screen_color );
		pglCopyTexSubImage2D( GL_TEXTURE_2D, 0, x, y, x, y, w, h );
	}
	if( copy_depth && tr.screen_depth.Initialized())
	{
		GL_Bind( GL_TEXTURE0, tr.screen_depth );
		pglCopyTexSubImage2D( GL_TEXTURE_2D, 0, x, y, x, y, w, h );
	}
}

/*
=================
World_ResolveLightShader

shared dynamic-light shader resolver: picks the light_bmodel uber-shader
directives for a light/surface pair. Extracted from Mod_ShaderLightForward so
the BSP30 surfaces and the format-neutral WorldScene surfaces use the same
resolver.
=================
*/
word World_ResolveLightShader( CDynLight *dl, const world_surface_t &surface )
{
	if( !dl )
		return 0;

	material_t *mat = surface.material;
	if( !mat || !mat->impl )
		return 0;

	char glname[64];
	char options[MAX_OPTIONS_LENGTH];

	Q_strncpy( glname, "forward/light_bmodel", sizeof( glname ));
	memset( options, 0, sizeof( options ));

	switch( dl->type )
	{
	case LIGHT_SPOT:
		GL_AddShaderDirective( options, "LIGHT_SPOT" );
		break;
	case LIGHT_OMNI:
		GL_AddShaderDirective( options, "LIGHT_OMNI" );
		break;
	case LIGHT_DIRECTIONAL:
		GL_AddShaderDirective( options, "LIGHT_PROJ" );
		break;
	}

	const bool mirror = surface.subview;
	const terrain_t *landscape = surface.terrain;

	if( CVAR_TO_BOOL( cv_brdf ))
		GL_AddShaderDirective( options, "APPLY_PBS" );

	if( CVAR_TO_BOOL( cv_bump ) || FBitSet( mat->flags, BRUSH_LIQUID ))
	{
		if( FBitSet( mat->flags, BRUSH_HAS_BUMP ) && !FBitSet( dl->flags, DLF_NOBUMP ))
		{
			// FIXME: all the waternormals should be encoded as first frame
			if( FBitSet( mat->flags, BRUSH_LIQUID ))
			{
				if( tr.waterTextures.Count() > 0 )
					GL_EncodeNormal( options, tr.waterTextures[0] );
			}
			else GL_EncodeNormal( options, mat->impl->gl_normalmap_id );
			GL_AddShaderDirective( options, "HAS_NORMALMAP" );
			GL_AddShaderDirective( options, "COMPUTE_TBN" );
		}
	}

	if( CVAR_TO_BOOL( cv_specular ) && FBitSet( mat->flags, BRUSH_HAS_SPECULAR ))
		GL_AddShaderDirective( options, "HAS_GLOSSMAP" );

	if( FBitSet( mat->flags, BRUSH_HAS_HEIGHTMAP ) && mat->impl->reliefScale > 0.0f )
	{
		if(( mat->impl->gl_heightmap_id != tr.blackTexture ) && ( cv_parallax->value > 0.0f ))
		{
			if( cv_parallax->value == 1.0f )
				GL_AddShaderDirective( options, "PARALLAX_SIMPLE" );
			else if( cv_parallax->value >= 2.0f )
				GL_AddShaderDirective( options, "PARALLAX_OCCLUSION" );
		}
	}

	if( FBitSet( mat->flags, BRUSH_MULTI_LAYERS ) && landscape )
	{
		GL_AddShaderDirective( options, va( "TERRAIN_NUM_LAYERS %i", landscape->numLayers ));
		GL_AddShaderDirective( options, "APPLY_TERRAIN" );

		if( landscape->indexmap.gl_diffuse_id.Initialized() && CVAR_TO_BOOL( r_detailtextures ) && glConfig.max_varying_floats > 48 )
			GL_AddShaderDirective( options, "HAS_DETAIL" );
	}
	else
	{
		if( FBitSet( mat->flags, BRUSH_HAS_DETAIL ) && CVAR_TO_BOOL( r_detailtextures ) && glConfig.max_varying_floats > 48 )
			GL_AddShaderDirective( options, "HAS_DETAIL" );
	}

	if( mirror && glConfig.max_varying_floats > 48 )
		GL_AddShaderDirective( options, "PLANAR_REFLECTION" );

	// debug visualization
	if( r_lightmap->value > 0.0f && r_lightmap->value <= 2.0f )
	{
		if( r_lightmap->value == 1.0f && worldmodel && worldmodel->lightdata )
			GL_AddShaderDirective( options, "LIGHTMAP_DEBUG" );
		else if( r_lightmap->value == 2.0f && FBitSet( world->features, WORLD_HAS_DELUXEMAP ))
			GL_AddShaderDirective( options, "LIGHTVEC_DEBUG" );
	}

	if( UseWeatherSurface( surface ))
		GL_AddShaderDirective( options, "APPLY_WEATHER" );

	// and finally select the render-mode
	if( FBitSet( mat->flags, BRUSH_LIQUID ))
	{
		GL_AddShaderDirective( options, "LIQUID_SURFACE" );
		if( tr.waterlevel >= 3 )
			GL_AddShaderDirective( options, "LIQUID_UNDERWATER" );
	}

	// R_RenderShadowmaps is skipped on fullbright worlds (including the PXWM
	// fullbright fallback), so sampling a stale shadow texture would discard
	// every lit fragment. Only request shadow sampling when maps were rendered.
	const bool shadowmaps_rendered = !R_FullBright();

	if( CVAR_TO_BOOL( r_shadows ) && shadowmaps_rendered && !FBitSet( dl->flags, DLF_NOSHADOWS ))
	{
		int shadow_smooth_type = static_cast<int>( r_shadows->value );
		// shadow cubemaps only support if GL_EXT_gpu_shader4 is support
		if( dl->type == LIGHT_DIRECTIONAL && CVAR_TO_BOOL( r_sunshadows ))
		{
			GL_AddShaderDirective( options, "APPLY_SHADOW" );
			if( shadow_smooth_type == 4 )
				GL_AddShaderDirective( options, "SHADOW_VOGEL_DISK" );
		}
		else
		{
			GL_AddShaderDirective( options, "APPLY_SHADOW" );
			if( shadow_smooth_type == 2 )
				GL_AddShaderDirective( options, "SHADOW_PCF2X2" );
			else if( shadow_smooth_type == 3 )
				GL_AddShaderDirective( options, "SHADOW_PCF3X3" );
			else if( shadow_smooth_type == 4 )
				GL_AddShaderDirective( options, "SHADOW_VOGEL_DISK" );
		}
	}

	if( tr.fogEnabled && !RP_CUBEPASS( ))
		GL_AddShaderDirective( options, "APPLY_FOG_EXP" );

	return GL_FindUberShader( glname, options );
}

/*
=================
World_TransformBounds

transform an AABB with a column-major 4x4 model matrix (null = identity)
=================
*/
void World_TransformBounds( const Vector &mins, const Vector &maxs, const float *m, Vector &outmins, Vector &outmaxs )
{
	if( !m )
	{
		outmins = mins;
		outmaxs = maxs;
		return;
	}

	ClearBounds( outmins, outmaxs );
	for( int i = 0; i < 8; ++i )
	{
		Vector p(
			( i & 1 ) ? maxs[0] : mins[0],
			( i & 2 ) ? maxs[1] : mins[1],
			( i & 4 ) ? maxs[2] : mins[2] );
		Vector w(
			m[0] * p[0] + m[4] * p[1] + m[8] * p[2] + m[12],
			m[1] * p[0] + m[5] * p[1] + m[9] * p[2] + m[13],
			m[2] * p[0] + m[6] * p[1] + m[10] * p[2] + m[14] );
		AddPointToBounds( w, outmins, outmaxs );
	}
}

/*
=================
World_ComputeVertexBasis

derive an orthonormal tangent basis for canonical vertices that carry no
authored tangent data (PXWM V1: geometry has position, normal and UV only)
=================
*/
void World_ComputeVertexBasis( world_vertex_t &vertex )
{
	Vector n = vertex.normal;

	if( n.Length() < 0.0001f )
		n = Vector( 0.0f, 0.0f, 1.0f );
	else n = n.Normalize();

	Vector t = ( std::fabs( n.z ) > 0.999f ) ? Vector( 1.0f, 0.0f, 0.0f ) : Vector( 0.0f, 0.0f, 1.0f ).Cross( n );
	t = t.Normalize();
	vertex.normal = n;
	vertex.tangent = t;
	vertex.binormal = n.Cross( t ).Normalize();
}

/*
=================
World_SelectCubemaps

pick the two nearest cubemaps for a surface point (same plane preference as
the BSP30 linker, fallback to default cubemap when the map has none)
=================
*/
void World_SelectCubemaps( const Vector &center, const Vector *plane_normal, mcubemap_t **out0, mcubemap_t **out1, float &lerp_factor )
{
	mcubemap_t *first = NULL;
	mcubemap_t *second = NULL;

	if( out0 ) *out0 = NULL;
	if( out1 ) *out1 = NULL;

	if( world->num_cubemaps > 0 )
	{
		float maxDist1 = 99999.0f;
		float maxDist2 = 99999.0f;
		mcubemap_t *fallback1 = NULL;
		mcubemap_t *fallback2 = NULL;

		for( int i = 0; i < world->num_cubemaps; i++ )
		{
			mcubemap_t *check = &world->cubemaps[i];
			float dist = VectorDistance( check->origin, center );

			// nearest two regardless of the plane, used when no probe lies
			// in front of the surface (same fallback as the BSP30 linker)
			if( dist < maxDist1 )
			{
				fallback2 = fallback1;
				fallback1 = check;
				maxDist1 = dist;
			}
			else if( dist < maxDist2 )
			{
				fallback2 = check;
				maxDist2 = dist;
			}
		}

		maxDist1 = 99999.0f;
		maxDist2 = 99999.0f;

		for( int i = 0; i < world->num_cubemaps; i++ )
		{
			mcubemap_t *check = &world->cubemaps[i];

			if( plane_normal && DotProduct( *plane_normal, check->origin - center ) < 0.0f )
				continue;

			float dist = VectorDistance( check->origin, center );

			if( dist < maxDist1 )
			{
				second = first;
				maxDist2 = maxDist1;
				first = check;
				maxDist1 = dist;
			}
			else if( dist < maxDist2 )
			{
				second = check;
				maxDist2 = dist;
			}
		}

		if( !first )
		{
			first = fallback1;
			second = fallback2;
		}
	}

	if( !first )
	{
		first = &world->defaultCubemap;
		second = &world->defaultCubemap;
	}
	else if( !second )
	{
		second = first;
	}

	if( out0 ) *out0 = first;
	if( out1 ) *out1 = second;

	float dist0 = ( first->origin - center ).Length();
	float dist1 = ( second->origin - center ).Length();
	float sum = dist0 + dist1;
	lerp_factor = ( sum > 0.0f ) ? ( dist0 / sum ) : 0.0f;
}

/*
=================
World_MapPxwmMaterial

central PXWM -> shared brush material flag mapping. V1 material names follow
the same conventions as WAD/BSP texture names; MATL flags are reserved for
future versioned compiler output and unknown bits are reported once instead of
being guessed silently.
=================
*/
void World_MapPxwmMaterial( material_t *mat, const char *name, const uint32_t pxwm_flags, const uint32_t pxwm_surface_flags, bool *flags_reported )
{
	if( !mat || !mat->impl )
		return;

	if( FBitSet( pxwm_flags, pxwm::kMaterialFullbright ))
		SetBits( mat->flags, BRUSH_FULLBRIGHT );

	if(( pxwm_flags & ~pxwm::kMaterialFullbright ) || pxwm_surface_flags )
	{
		if( flags_reported && !*flags_reported )
		{
			*flags_reported = true;
			ALERT( at_warning, "PXWM material '%s': MATL flags 0x%08x/0x%08x are not mapped yet\n",
				name ? name : "", unsigned( pxwm_flags ), unsigned( pxwm_surface_flags ));
		}
	}

	if( !name )
		name = "";

	const bool alpha = ( name[0] == '{' );
	const bool liquid = ( name[0] == '!' ) || !Q_strnicmp( name, "water", 5 ) || !Q_strnicmp( name, "!scroll", 7 );

	if( alpha )
		SetBits( mat->flags, BRUSH_TRANSPARENT | BRUSH_HAS_ALPHA );

	if( !Q_strnicmp( name, "scroll", 6 ))
		SetBits( mat->flags, BRUSH_CONVEYOR );

	if( !Q_strnicmp( name, "{scroll", 7 ))
		SetBits( mat->flags, BRUSH_CONVEYOR | BRUSH_TRANSPARENT );

	if( !Q_strnicmp( name, "mirror", 6 ) || !Q_strnicmp( name, "reflect", 7 ))
		SetBits( mat->flags, BRUSH_REFLECT );

	if( !Q_strnicmp( name, "movie", 5 ))
		SetBits( mat->flags, BRUSH_FULLBRIGHT );

	if( liquid )
	{
		// liquid surface should be smooth and reflective (same as BSP30)
		SetBits( mat->flags, BRUSH_REFLECT | BRUSH_LIQUID );
		mat->impl->smoothness = 1.0f;
		mat->impl->reflectScale = 1.0f;
		mat->impl->refractScale = 2.5f;

		if( tr.waterTextures.Count() > 0 )
			SetBits( mat->flags, BRUSH_HAS_BUMP );

		if( !Q_strnicmp( name, "!scroll", 7 ))
			SetBits( mat->flags, BRUSH_CONVEYOR );
	}
}

/*
=================
World_ApplyMaterialDesc

copy .mat description params into a renderer material (same field set the
BSP30 loader applies while building world materials)
=================
*/
/*
=================
World_OverrideLiquidColor

scripts/liquid_colors.txt: <texture> <red> <green> <blue> <density> [map]
a line for the loaded map is stronger than one for all maps
=================
*/
void World_OverrideLiquidColor( const char *texture, byte *color )
{
	char *file = (char *)gEngfuncs.COM_LoadFile( "scripts/liquid_colors.txt", 5, nullptr );
	if( !file )
		return;

	char map[64] = {};
	if( worldmodel )
		COM_FileBase( worldmodel->name, map );

	bool found_for_map = false;
	for( const char *line = file; *line; )
	{
		const size_t length = strcspn( line, "\n" );
		char text[256] = {};
		Q_strncpy( text, line, Q_min( length + 1, sizeof( text )));
		line += length + ( line[length] ? 1 : 0 );

		if( char *comment = strstr( text, "//" ))
			*comment = '\0';

		char name[64] = {}, only_map[64] = {};
		int values[4];
		if( sscanf( text, "%63s %d %d %d %d %63s", name, &values[0], &values[1], &values[2], &values[3], only_map ) < 5 )
			continue;
		if( Q_stricmp( name, texture ) || ( only_map[0] ? Q_stricmp( only_map, map ) != 0 : found_for_map ))
			continue;

		found_for_map = only_map[0] != 0;
		for( int i = 0; i < 4; i++ )
			color[i] = byte( bound( 0, values[i], 255 ));
	}
	gEngfuncs.COM_FreeFile( file );
}

void World_ApplyMaterialDesc( material_t *mat, const matdesc_t *desc )
{
	if( !mat || !mat->impl || !desc )
		return;

	mat->impl->smoothness = desc->smoothness;
	mat->impl->detailScale[0] = desc->detailScale[0];
	mat->impl->detailScale[1] = desc->detailScale[1];
	mat->impl->reflectScale = desc->reflectScale;
	mat->impl->refractScale = desc->refractScale;
	mat->impl->aberrationScale = desc->aberrationScale;
	mat->impl->reliefScale = desc->reliefScale;
	mat->effects = desc->effects;
}

/*
=================
WorldScene_SetupSkyView / WorldScene_HasLightProbes / WorldScene_SampleLightProbe
/ WorldScene_BuildDrawLists

format-neutral entry points used by gl_rmain.cpp / gl_slight.cpp. BSP30 world
surfaces are drawn through the shared solid/translucent draw lists; PXWM
surfaces join the same lists via WorldScene_BuildDrawLists (opaque ->
solid_faces, liquids -> trans_list) and are rendered by the shared pass code.
=================
*/
void WorldScene_BuildDrawLists( void )
{
	Pxwm_AddWorldDrawLists();
}

void WorldScene_SetupSkyView( void )
{
	Pxwm_SetupSkyView();
}

bool WorldScene_HasLightProbes( void )
{
	return Pxwm_HasLightProbes();
}

bool WorldScene_SampleLightProbe( const Vector &point, mstudiolight_t *light )
{
	return Pxwm_SampleLight( point, light );
}
