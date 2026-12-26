/*
gl_primitive.cpp - rendering primitives
Copyright (C) 2018 Uncle Mike

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/

#include "gl_common.h"
#include <stringlib.h>
#include "pm_defs.h"
#include "event_api.h"
#include "gl_local.h"
#include "gl_studio.h"
#include "gl_world.h"
#include "gl_grass.h"
#include "gl_cvars.h"
#include "world_scene.h"

void CSolidEntry :: SetRenderPrimitive( const Vector verts[4], const Vector4D &color, TextureHandle texture, int rendermode )
{
	m_bDrawType = DRAWTYPE_QUAD;
	m_iStartVertex = RI->frame.primverts.Count();

	for( int i = 0; i < 4; i++ )
		RI->frame.primverts.AddToTail( verts[i] );
	m_iColor = PackRGBA( color.x * 255, color.y * 255, color.z * 255, color.w * 255 );
	m_iRenderMode = rendermode;
	m_hTexture = texture;
}

void CSolidEntry :: SetRenderParticle( const particle_quad_t &quad, const Vector4D &color, TextureHandle texture, int rendermode )
{
	m_bDrawType = DRAWTYPE_PARTICLE;
	m_iStartVertex = RI->frame.particles.AddToTail( quad );
	m_iColor = PackRGBA( bound( 0.0f, color.x, 1.0f ) * 255, bound( 0.0f, color.y, 1.0f ) * 255, bound( 0.0f, color.z, 1.0f ) * 255, bound( 0.0f, color.w, 1.0f ) * 255 );
	m_iRenderMode = rendermode;
	m_hTexture = texture;
}

void CSolidEntry :: SetRenderSurface( msurface_t *surface, word hProgram )
{
	m_bDrawType = DRAWTYPE_SURFACE;
	m_pSurf = surface;
	m_pParentEntity = RI->currententity;
	m_pRenderModel = RI->currentmodel;
	m_hProgram = hProgram;
}

void CSolidEntry :: SetRenderMesh( vbomesh_t *mesh, word hProgram )
{
	m_bDrawType = DRAWTYPE_MESH;
	m_pMesh = mesh;
	m_pParentEntity = RI->currententity;
	m_pRenderModel = RI->currentmodel;
	m_hProgram = hProgram;
}

void CSolidEntry :: SetRenderWorldSurface( world_scene_surface_t *surface, word hProgram )
{
	m_bDrawType = DRAWTYPE_WORLD_SURFACE;
	m_pWorldSurf = surface;
	m_pParentEntity = surface && surface->render.entity ? surface->render.entity : RI->currententity;
	m_pRenderModel = RI->currentmodel;
	m_hProgram = hProgram;
}

void CTransEntry :: ComputeViewDistance( const Vector &absmin, const Vector &absmax )
{
#if 1
	m_flViewDist = CalcSqrDistanceToAABB( absmin, absmax, GetVieworg( ));
#else
	Vector origin = (absmin + absmax) * 0.5f; 
	m_flViewDist = DotProduct( origin, GetVForward() ) - RI->view.planedist;
//	m_flViewDist = VectorDistance2( origin, GetVieworg( ));
#endif
}

void CTransEntry :: ComputeScissor( const Vector &absmin, const Vector &absmax )
{
	ComputeViewDistance( absmin, absmax );

	if( R_ScissorForAABB( absmin, absmax, &m_vecRect.x, &m_vecRect.y, &m_vecRect.z, &m_vecRect.w ))
		m_bScissorReady = true;
	else m_bScissorReady = false;
}

void CTransEntry::RequestScreencopy(bool copyColor, bool copyDepth)
{
	if (!m_bScissorReady) {
		return;
	}

	ASSERT(copyColor || copyDepth);
	float y2 = (float)RI->view.port[3] - m_vecRect.w - m_vecRect.y;
	World_CaptureScreencopy( int(m_vecRect.x), int(y2), int(m_vecRect.z), int(m_vecRect.w), copyColor, copyDepth );
}

void CTransEntry :: RenderScissorDebug( void )
{
	if( !m_bScissorReady ) return;

	R_DrawScissorRectangle( m_vecRect.x, m_vecRect.y, m_vecRect.z, m_vecRect.w );
}