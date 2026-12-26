/*
trigger_xen_return.cpp - takes the player back from Xen after a jump with the displacer
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "trigger_teleport.h"
#include "player.h"
#include "weapon_alien.h"

static const sound_script_default_t SOUND_TELEPORT = { "XenReturn.Teleport", CHAN_STATIC, { "weapons/displacer_self.wav" } };

class CTriggerXenReturn : public CTriggerTeleport
{
	DECLARE_CLASS( CTriggerXenReturn, CTriggerTeleport );
public:
	void Precache() override { PrecacheSoundScript( SOUND_TELEPORT ); }
	void Spawn() override
	{
		Precache();
		BaseClass::Spawn();
		SetTouch( &CTriggerXenReturn::ReturnTouch );
	}
	void EXPORT ReturnTouch( CBaseEntity *pOther );

	DECLARE_DATADESC();
};

LINK_ENTITY_TO_CLASS( trigger_xen_return, CTriggerXenReturn );

BEGIN_DATADESC( CTriggerXenReturn )
	DEFINE_FUNCTION( ReturnTouch ),
END_DATADESC()

void CTriggerXenReturn::ReturnTouch( CBaseEntity *pOther )
{
	CBasePlayer *player = pOther->IsPlayer() ? static_cast<CBasePlayer *>( pOther ) : NULL;
	CBaseEntity *target = Displacer_EarthTarget( player ? player->m_vecDisplacerReturn : pOther->GetAbsOrigin( ));
	if( !target || !( player || FBitSet( pOther->pev->flags, FL_MONSTER )))
		return;

	const Vector origin = target->GetAbsOrigin() + Vector( 0.0f, 0.0f, 1.0f - pOther->pev->mins.z );
	const Vector angles = target->GetAbsAngles();
	ClearBits( pOther->pev->flags, FL_ONGROUND );
	pOther->Teleport( &origin, &angles, &g_vecZero );
	if( player )
	{
		player->pev->v_angle = angles;
		player->pev->fixangle = TRUE;
		player->LeaveXen();
	}
	pOther->EmitSoundScript( SOUND_TELEPORT.name );
}
