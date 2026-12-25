/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/
// What the gonome tears out of itself and throws.
#pragma once
#include "bullsquid_split.h"

class CGonomeGuts : public CSquidSpit
{
	DECLARE_CLASS( CGonomeGuts, CSquidSpit );
public:
	static constexpr float SPEED = 900.0f;

	void Spawn( void ) override;
	void Precache( void ) override;
	void Touch( CBaseEntity *pOther ) override;

	static CGonomeGuts *Create( CBaseEntity *owner, const Vector &origin );
	static CGonomeGuts *Shoot( CBaseEntity *owner, const Vector &origin, const Vector &velocity );
	void Hold( CBaseEntity *owner );	// at the first attachment of the owner
	void Throw( const Vector &origin, const Vector &velocity );
};
