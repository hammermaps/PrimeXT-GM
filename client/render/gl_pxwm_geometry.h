/*
gl_pxwm_geometry.h - keeps only the needed geometry of PXWM worlds in video memory
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/
#pragma once

#include <cstdint>
#include <vector>

struct world_scene_t;
struct world_scene_surface_t;
struct world_vertex_t;

// Sorts the surfaces by place and gives each one an own range of vertices in this order.
void Pxwm_GeometryArrange( std::vector<world_scene_surface_t> &surfaces, std::vector<uint32_t> &indices, std::vector<world_vertex_t> &vertices );
// Describes the vertices for the bound vertex array and array buffer.
void Pxwm_GeometrySetAttribs( void );
// The buffers of the scene must exist, their storage is created here.
void Pxwm_GeometryInit( world_scene_t &scene );
void Pxwm_GeometryFree( void );

// once per frame, before anything is drawn
void Pxwm_GeometryFrame( void );
// Loads the surface if needed and returns its first index in the index buffer. The
// result is valid for this frame. Changes the binding of GL_ARRAY_BUFFER.
uint32_t Pxwm_GeometryUse( const world_scene_surface_t &surface );
void Pxwm_GeometryInfo_f( void );
