/*
gl_lightgroup.h - drawing several omni lights in a single pass
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#ifndef GL_LIGHTGROUP_H
#define GL_LIGHTGROUP_H

#include "gl_local.h"
#include <vector>

// Visible lights that are drawn together. Only omni lights with overlapping bounds
// and equal shader options are grouped, every other light is a group of its own.
struct light_group_t
{
	CDynLight	*lights[MAX_LIGHT_GROUP];
	int	count;
};

typedef std::vector<CSolidEntry> light_list_t;

void R_CollectLightGroups( bool skipCulling, std::vector<light_group_t> &groups );
// sets the lights of the pass and the scissor, bit n of the mask stands for light n of the group
void R_BeginLightPass( const light_group_t &group, int mask );
void R_EndLightPass( void );
// program for the current pass that belongs to the program for a single light
word R_LightGroupShader( word hProgram );
// true if the uniform has been set with the values of several lights
bool R_SetLightGroupUniform( uniform_t *u );

/*
=================
R_SplitLightLists

lists[n] holds the entries lit by light n of a group in the order of the source list.
Sorts them by the set of lights, so that split[mask] can be drawn in a single pass.
=================
*/
template<class T> void R_SplitLightLists( const T &source, const light_list_t *lists, int count, light_list_t *split )
{
	size_t next[MAX_LIGHT_GROUP] = {};

	for( int mask = 0; mask < ( 1 << MAX_LIGHT_GROUP ); mask++ )
		split[mask].clear();

	for( int i = 0; i < source.Count(); i++ )
	{
		const CSolidEntry &entry = source[i];
		const CSolidEntry *found = NULL;
		int mask = 0;

		for( int n = 0; n < count; n++ )
		{
			if( next[n] >= lists[n].size( ))
				continue;

			const CSolidEntry &lit = lists[n][next[n]];
			if( lit.m_bDrawType != entry.m_bDrawType || lit.m_pSurf != entry.m_pSurf )
				continue;
			// entities with the same model share the meshes
			if( entry.m_bDrawType == DRAWTYPE_MESH && lit.m_pParentEntity != entry.m_pParentEntity )
				continue;

			found = &lit;
			mask |= 1 << n;
			next[n]++;
		}

		if( found )
			split[mask].push_back( *found );
	}
}

#endif//GL_LIGHTGROUP_H
