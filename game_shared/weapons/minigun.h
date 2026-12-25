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
#include "gun.h"

#define WEAPON_MINIGUN		28

extern const gun_params_t g_minigunParams;

// a gun fed from the carried ammo that has to spin up; the secondary attack keeps the barrels turning
class CMinigunWeaponContext : public CGunWeaponContext
{
public:
	explicit CMinigunWeaponContext( std::unique_ptr<IWeaponLayer> &&layer );

	int GetItemInfo( ItemInfo *p ) const override;
	void PrimaryAttack() override;
	void SecondaryAttack() override;
	bool Deploy() override;
	void Holster() override;
	void Reload() override {}
	void WeaponIdle() override;

protected:
	bool HasRound() const override;
	void SpendRound() override;

private:
	// kept in m_iLaserActive, which is predicted and saved
	enum { STOPPED = 0, SPINNING_UP, FIRING, TURNING };

	bool SpinUp();
	void Turn();
	void Sound( const char *script );
	void SetSpeed( float factor );
};
