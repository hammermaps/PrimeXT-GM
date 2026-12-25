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

#pragma once

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "weapons.h"
#include "nodes.h"
#include "player.h"
#include "soundent.h"
#include "gamerules.h"
#include "ggrenade.h"
#include "skill.h"
#include <cfloat>

class CSqueakGrenade : public CGrenade
{
	DECLARE_CLASS(CSqueakGrenade, CGrenade);
public:

	bool IsDisplaceable(void) const override { return true; }
	void Spawn(void);
	void Precache(void);
	int  Classify(void);
	void SuperBounceTouch(CBaseEntity *pOther);
	void HuntThink(void);
	int  BloodColor(void) { return BLOOD_COLOR_YELLOW; }
	void Killed(entvars_t *pevAttacker, int iGib);
	void GibMonster(void);

	DECLARE_DATADESC();

	virtual const char *DefaultModel(void) { return "models/w_squeak.mdl"; }
	virtual float DefaultHealth(void) { return gSkillData.snarkHealth; }
	virtual float BiteDamage(void) { return gSkillData.snarkDmgBite; }
	virtual float PopDamage(void) { return gSkillData.snarkDmgPop; }
	virtual float AddedPopDamage(void) { return gSkillData.snarkDmgPop; }	// after each bite
	virtual float MaxPopDamage(void) { return FLT_MAX; }

	static float m_flNextBounceSoundTime;

	float m_flDie;
	Vector m_vecTarget;
	float m_flNextHunt;
	float m_flNextHit;
	Vector m_posPrev;
	EHANDLE m_hOwner;
	int m_iMyClass;
};
