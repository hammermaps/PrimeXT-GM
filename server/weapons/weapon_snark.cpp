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

#include "weapon_snark.h"
#include "weapon_layer.h"
#include "weapons/snark.h"
#include "server_weapon_layer_impl.h"
#include "monster_snark.h"

LINK_ENTITY_TO_CLASS( weapon_snark, CSqueak );

class CPenguin : public CSqueak
{
public:
	CPenguin() : CSqueak(g_penguinWeapon) {}
};
LINK_ENTITY_TO_CLASS( weapon_penguin, CPenguin );

CSqueak::CSqueak(const squeak_weapon_t &params) : m_params(params)
{
	auto layerImpl = std::make_unique<CServerWeaponLayerImpl>(this);
	auto contextImpl = std::make_unique<CSqueakWeaponContext>(std::move(layerImpl), params);
	m_pWeaponContext = std::move(contextImpl);
}

void CSqueak::Spawn()
{
	Precache();
	SET_MODEL(ENT(pev), m_params.worldModel);
	FallInit();//get ready to fall down.
		
	pev->sequence = 1;
	pev->animtime = gpGlobals->time;
	pev->framerate = 1.0;
}

void CSqueak::Precache()
{
	PRECACHE_MODEL(m_params.worldModel);
	PRECACHE_MODEL(m_params.viewModel);
	PRECACHE_MODEL(m_params.playerModel);
	PRECACHE_SOUND("squeek/sqk_hunt2.wav");
	PRECACHE_SOUND("squeek/sqk_hunt3.wav");
	UTIL_PrecacheOther(m_params.monster);
}
