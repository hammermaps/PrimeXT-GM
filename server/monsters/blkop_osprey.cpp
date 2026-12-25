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

// The transport of the Black Ops: an osprey that lets assassins down the rope. Ported from halflife-featureful.
#include "osprey.h"

class CBlkopOsprey : public COsprey
{
	DECLARE_CLASS( CBlkopOsprey, COsprey );
public:
	int Classify( void ) override { return m_iClass ? m_iClass : CLASS_HUMAN_BLACKOPS; }

protected:
	const fleet_t &Fleet( void ) override
	{
		static const fleet_t fleet = { "models/blkop_osprey.mdl", "monster_male_assassin",
			"models/blkop_tailgibs.mdl", "models/blkop_bodygibs.mdl", "models/blkop_enginegibs.mdl" };
		return fleet;
	}
	// a random face like the ones that are placed in a map
	void PrepareTrooper( CBaseMonster *pTrooper ) override { pTrooper->SetBodygroup( 1, RANDOM_LONG( 0, 1 )); }
};

LINK_ENTITY_TO_CLASS( monster_blkop_osprey, CBlkopOsprey );
