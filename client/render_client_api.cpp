/*
render_client_api.cpp - implementation of client callbacks for the renderer
Copyright (C) 2026 SNMetamorph

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/

#include "hud.h"
#include "enginecallback.h"
#include "utils.h"
#include "r_view.h"
#include "postfx_controller.h"
#include "imgui_manager.h"
#include "visualizer/debug_visualizer.h"
#include "render_api/renderer_callbacks.h"
#include "weapon_templates.h"
#include "render_api/renderer_public.h"

static void RenderClient_GetScreenSize( int *width, int *height )
{
	*width = gHUD.m_scrinfo.iWidth;
	*height = gHUD.m_scrinfo.iHeight;
}

static int RenderClient_GetViewModelIndex( void )
{
	const weapon_template_ptr source = WeaponTemplates_FindBehavior( gHUD.m_Ammo.CurrentWeaponId( ));
	if( source && source->zoomHidesViewModel && gHUD.m_iFOV > 0 && gHUD.m_iFOV <= source->zoomFov )
		return 0;
	return gHUD.m_iViewModelIndex;
}

static bool RenderClient_IsViewModelMirrored( void )
{
	const weapon_template_ptr source = WeaponTemplates_FindBehavior( gHUD.m_Ammo.CurrentWeaponId( ));
	return source && source->mirrorViewModel;
}

static int RenderClient_GetCurrentMessageNum( void )
{
	return r_currentMessageNum;
}

static bool RenderClient_IsThirdPerson( void )
{
	return CL_IsThirdPerson() ? true : false;
}

static bool RenderClient_IsDead( void )
{
	return CL_IsDead() ? true : false;
}

static void RenderClient_CalcFirstPersonRefdef( struct ref_params_s *pparams )
{
	V_CalcFirstPersonRefdef( pparams );
}

static void RenderClient_StudioEvent( const struct mstudioevent_s *event, const struct cl_entity_s *entity )
{
	HUD_StudioEvent( event, entity );
}

static void RenderClient_DrawNormalTriangles( void )
{
	HUD_DrawNormalTriangles();
}

static void RenderClient_DrawTransparentTriangles( void )
{
	HUD_DrawTransparentTriangles();
}

static void RenderClient_NewMap( void )
{
	CL_NewMap();
}

static void RenderClient_GetPostFxState( CPostFxParameters *state )
{
	*state = g_PostFxController.GetState();
}

static IDebugVisualizer *RenderClient_GetDebugVisualizer( void )
{
	return &CDebugVisualizer::GetInstance();
}

static void RenderClient_ImGuiManagerInitialize( void )
{
	g_ImGuiManager.Initialize();
}

static void RenderClient_ImGuiManagerTerminate( void )
{
	g_ImGuiManager.Terminate();
}

static void RenderClient_ImGuiManagerNewFrame( void )
{
	g_ImGuiManager.NewFrame();
}

static const unsigned char *RenderClient_LoadFile( const char *path, size_t *size )
{
	if( size ) *size = 0;
	if( !path || !*path )
		return NULL;
	int length = 0;
	byte *buf = gEngfuncs.COM_LoadFile( path, 0, &length );
	if( !buf )
	{
		// PXWM maps use the maps/<name>.bsp lookup name; fall back to the
		// actual .pxwm file when the engine selected that format.
		const size_t len = strlen( path );
		if( len > 4 && !Q_stricmp( path + len - 4, ".bsp" ))
		{
			char pxwmPath[MAX_PATH];
			if( len - 4 < sizeof( pxwmPath ))
			{
				memcpy( pxwmPath, path, len - 4 );
				Q_strcpy( pxwmPath + len - 4, ".pxwm" );
				buf = gEngfuncs.COM_LoadFile( pxwmPath, 0, &length );
			}
		}
	}
	if( buf && size ) *size = (size_t)length;
	return buf;
}

static void RenderClient_FreeFile( const void *buffer )
{
	if( buffer ) gEngfuncs.COM_FreeFile( (void *)buffer );
}

/*
====================
RenderClientAPI_Init

register client callbacks for the renderer
====================
*/
void RenderClientAPI_Init( void )
{
	renderer_client_api_t api = {};

	api.GetScreenSize = RenderClient_GetScreenSize;
	api.GetViewModelIndex = RenderClient_GetViewModelIndex;
	api.IsViewModelMirrored = RenderClient_IsViewModelMirrored;
	api.GetCurrentMessageNum = RenderClient_GetCurrentMessageNum;
	api.IsThirdPerson = RenderClient_IsThirdPerson;
	api.IsDead = RenderClient_IsDead;
	api.CalcFirstPersonRefdef = RenderClient_CalcFirstPersonRefdef;
	api.StudioEvent = RenderClient_StudioEvent;
	api.DrawNormalTriangles = RenderClient_DrawNormalTriangles;
	api.DrawTransparentTriangles = RenderClient_DrawTransparentTriangles;
	api.NewMap = RenderClient_NewMap;
	api.GetPostFxState = RenderClient_GetPostFxState;
	api.GetDebugVisualizer = RenderClient_GetDebugVisualizer;
	api.SetRendererAPI = Renderer_PublishAPI;
	api.ImGuiManagerInitialize = RenderClient_ImGuiManagerInitialize;
	api.ImGuiManagerTerminate = RenderClient_ImGuiManagerTerminate;
	api.ImGuiManagerNewFrame = RenderClient_ImGuiManagerNewFrame;
	api.LoadFile = RenderClient_LoadFile;
	api.FreeFile = RenderClient_FreeFile;

	Renderer_SetClientAPI( api );
}
