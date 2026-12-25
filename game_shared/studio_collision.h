/*
studio_collision.h - collision shape inside of a studio model
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later

A body part with the name "collision" holds the triangles for contact. Its first
model is blank, so nothing of it is drawn as long as "body" does not select it.
Models without this part collide with what they show.
*/

#pragma once
#include "studio.h"

#define STUDIO_COLLISION_PART	"collision"

// NULL if the model has no collision shape
inline const mstudiomodel_t *Studio_CollisionModel( const studiohdr_t *phdr )
{
	const mstudiobodyparts_t *parts = (const mstudiobodyparts_t *)((const byte *)phdr + phdr->bodypartindex);

	for( int i = 0; i < phdr->numbodyparts; i++ )
	{
		if( Q_stricmp( parts[i].name, STUDIO_COLLISION_PART ))
			continue;

		const mstudiomodel_t *models = (const mstudiomodel_t *)((const byte *)phdr + parts[i].modelindex);
		for( int j = parts[i].nummodels - 1; j >= 0; j-- )
			if( models[j].nummesh > 0 && models[j].numverts > 0 )
				return &models[j];
	}
	return NULL;
}

// the model of a body part things collide with, NULL if this part is not solid
inline const mstudiomodel_t *Studio_SolidModel( const studiohdr_t *phdr, int part, int body )
{
	const mstudiobodyparts_t *pbodypart = (const mstudiobodyparts_t *)((const byte *)phdr + phdr->bodypartindex) + part;
	const mstudiomodel_t *models = (const mstudiomodel_t *)((const byte *)phdr + pbodypart->modelindex);
	const mstudiomodel_t *collision = Studio_CollisionModel( phdr );

	if( collision )
		return ( collision >= models && collision < models + pbodypart->nummodels ) ? collision : NULL;
	return &models[( body / pbodypart->base ) % pbodypart->nummodels];
}
