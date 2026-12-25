/*
game_number.cpp - holds a number
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"

class CGameNumber : public CPointEntity
{
	DECLARE_CLASS( CGameNumber, CPointEntity );
public:
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	bool CalcRatio( CBaseEntity *locus, float *result ) override { *result = pev->frags; return true; }
};

LINK_ENTITY_TO_CLASS( game_number, CGameNumber );

void CGameNumber::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	switch( useType )
	{
	case USE_OFF: pev->frags--; break;
	case USE_SET: pev->frags = value; break;
	default: pev->frags++; break;
	}
}
