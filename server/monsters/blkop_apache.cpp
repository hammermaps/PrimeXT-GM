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
// The black Apache of the Black Ops: monster_apache with another model. Ported from halflife-featureful.

#include	"apache.h"

class CBlkopApache : public CApache
{
	DECLARE_CLASS( CBlkopApache, CApache );
public:
	void Spawn( void )
	{
		SetDefaultModel();
		BaseClass::Spawn();
	}

	void Precache( void )
	{
		SetDefaultModel();
		BaseClass::Precache();
	}

	int Classify( void ) { return m_iClass ? m_iClass : CLASS_HUMAN_BLACKOPS; }

private:
	void SetDefaultModel( void )
	{
		if( !pev->model )
			pev->model = MAKE_STRING( "models/blkop_apache.mdl" );
	}
};

LINK_ENTITY_TO_CLASS( monster_blkop_apache, CBlkopApache );
