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
// func_vehicle: a brush the player can drive. PhysX moves a body on four sprung wheels,
// the brush follows it as a pusher and so carries riders and shoves what is in its way.
// Keys and behaviour from halflife-featureful.

#ifndef FUNC_VEHICLE_H
#define FUNC_VEHICLE_H

class CBasePlayer;
class CPathTrack;

class CFuncVehicle : public CBaseDelay
{
	DECLARE_CLASS( CFuncVehicle, CBaseDelay );
public:
	void Spawn() override;
	void Precache() override;
	void KeyValue( KeyValueData *pkvd ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	void Blocked( CBaseEntity *pOther ) override;
	void UpdateOnRemove() override;
	int ObjectCaps() override;

	BOOL OnControls( CBaseEntity *pTest ) override;
	void SetControls( entvars_t *pevControls );

	// the player takes the wheel, false if not possible
	bool StartDriving( CBasePlayer *pPlayer );
	// every frame while the player holds the controls
	void Drive( CBasePlayer *pPlayer );
	float GetDriveSpeed() const { return m_flDriveSpeed; }
	float GetTopSpeed() const { return m_flMaxSpeed; }

	DECLARE_DATADESC();

private:
	void Place();
	void DriveThink();
	void CreateBody();
	void Release();
	void Stop();
	void UpdateSound();
	Vector SeatPosition();

	EHANDLE m_hDriver;
	EHANDLE m_hProxy;
	string_t m_iszProxyName;
	string_t m_iszEngineSound;
	string_t m_iszBrakeSound;
	string_t m_iszIgnitionSound;
	float m_flLength, m_flWidth, m_flHeight;
	float m_flStartSpeed, m_flReverseSpeed, m_flMaxSpeed;
	float m_flAcceleration, m_flDeceleration;
	float m_flVolume;
	float m_flDriveSpeed;
	float m_flRideHeight;
	float m_flNextSound;
	int m_iSounds;
	Vector m_vecControlMins, m_vecControlMaxs;
	Vector m_vecSeat;		// place of the driver, local
	bool m_fStopSoundAtHalt;
	bool m_fSoundPlaying;
	int m_iBody;			// of the physics, made anew after loading
};

#endif // FUNC_VEHICLE_H
