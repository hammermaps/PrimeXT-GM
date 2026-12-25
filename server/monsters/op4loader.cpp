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
// The power loader of Opposing Force: scenery which plays sequences and can't be damaged. Ported from halflife-featureful.

#include	"genericmonster.h"

class CLoader : public CGenericMonster
{
	DECLARE_CLASS( CLoader, CGenericMonster );
public:
	void Spawn( void )
	{
		if( !pev->model )
			pev->model = MAKE_STRING( "models/loader.mdl" );
		if( !pev->health )
			pev->health = 100;
		m_bloodColor = DONT_BLEED;
		BaseClass::Spawn();
		pev->takedamage = DAMAGE_NO;
	}

	int Classify( void ) { return m_iClass ? m_iClass : CLASS_NONE; }

	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType )
	{
		UTIL_Ricochet( ptr->vecEndPos, RANDOM_FLOAT( 1.0f, 2.0f ));
	}
};

LINK_ENTITY_TO_CLASS( monster_op4loader, CLoader );
