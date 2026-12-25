/*
physic.h - an abstract class for physics subsystem
Copyright (C) 2012 Uncle Mike

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/
#ifndef PHYSIC_H
#define PHYSIC_H

#include "vector.h"

class Vector;
class Vector4D;
class CBaseEntity;
class matrix4x4;

// a vehicle of the physics: its nose is at -X of the local bounds
struct vehicle_setup_t
{
	float	rideHeight;		// height of the origin over the ground
	Vector	origin, angles;
	Vector	mins, maxs;		// around the origin
	float	maxSpeed, reverseSpeed;
	float	acceleration, deceleration;	// units per second squared
};

class IPhysicLayer
{
public:
	enum class ForceMode
	{
		Force,			//!< parameter is a force (N) or torque (Nm) — depends on mass/inertia
		Impulse,		//!< parameter is an impulse (N·s) or angular impulse (Nm·s) — mass/inertia dependent
		VelocityChange,	//!< parameter is a velocity change (distance/time) or angular velocity change (rad/s) — mass/inertia independent
		Acceleration	//!< parameter is an acceleration (distance/time²) or angular acceleration (rad/s²) — mass/inertia independent
	};

	virtual void	InitPhysic( void ) = 0;
	virtual void	FreePhysic( void ) = 0;
	virtual void	Update( float flTime ) = 0;
	virtual void	EndFrame( void ) = 0;
	virtual bool	Initialized( void ) = 0;
	virtual void	RemoveBody( struct edict_s *pEdict ) = 0;
	virtual void	*CreateBodyFromEntity( CBaseEntity *pEntity ) = 0;
	virtual void	MakeDebris( CBaseEntity *pEntity ) = 0;
	virtual void	*CreateBoxFromEntity( CBaseEntity *pObject ) = 0;
	virtual void	*CreateKinematicBodyFromEntity( CBaseEntity *pEntity ) = 0;
	virtual void	*CreateStaticBodyFromEntity( CBaseEntity *pObject ) = 0;
	virtual void	*CreateVehicle( CBaseEntity *pObject, int scriptName = 0 ) = 0;
	virtual void	*CreateTriggerFromEntity( CBaseEntity *pEntity ) = 0;

	// vehicles are bodies of their own, an entity follows them; 0 = none
	virtual int		CreateRaycastVehicle( const vehicle_setup_t &setup ) = 0;
	virtual void	RemoveRaycastVehicle( int id ) = 0;
	virtual void	SetVehicleInput( int id, float throttle, float steer ) = 0;
	virtual void	SetVehicleOccupied( int id, bool occupied ) = 0;
	virtual void	SetVehiclePose( int id, const Vector &origin, const Vector &angles, float keepVelocity ) = 0;
	virtual bool	GetVehicleState( int id, Vector &origin, Vector &angles, float &speed ) = 0;
	// ropes are chains of bodies of their own; 0 = none. The points are the
	// joints, the first one is fixed to the world.
	virtual int		CreateRope( const Vector *points, const Vector *velocities, const float *lengths, int count ) = 0;
	virtual void	RemoveRope( int id ) = 0;
	virtual bool	GetRopeState( int id, Vector *points, Vector *velocities, int count ) = 0;
	virtual void	SetRopeAnchor( int id, const Vector &anchor ) = 0;
	virtual void	PushRope( int id, int point, const Vector &velocityChange ) = 0;
	virtual void	SetRopeLoad( int id, int point ) = 0;

	virtual void	*RestoreBody( CBaseEntity *pEntity ) = 0;
	virtual void	SaveBody( CBaseEntity *pObject ) = 0;
	virtual void	SetOrigin( CBaseEntity *pEntity, const Vector &origin ) = 0;
	virtual void	SetAngles( CBaseEntity *pEntity, const Vector &angles ) = 0;
	virtual void	SetVelocity( CBaseEntity *pEntity, const Vector &velocity ) = 0;
	virtual void	SetAvelocity( CBaseEntity *pEntity, const Vector &velocity ) = 0;
	virtual void	MoveObject( CBaseEntity *pEntity, const Vector &finalPos ) = 0;
	virtual void	RotateObject( CBaseEntity *pEntity, const Vector &finalAngle ) = 0;
	virtual void	SetLinearMomentum( CBaseEntity *pEntity, const Vector &velocity ) = 0;
	virtual void	AddImpulse( CBaseEntity *pEntity, const Vector &impulse, const Vector &position, float factor ) = 0;
	virtual void	AddForce( CBaseEntity *pEntity, const Vector &force, ForceMode mode = ForceMode::Force ) = 0;
	virtual void	AddTorque( CBaseEntity *pEntity, const Vector &torque, ForceMode mode = ForceMode::Force ) = 0;
	virtual void	SetHoldableTarget( CBaseEntity *pEntity, const Vector &targetOrigin, const Vector4D &targetQuat ) = 0;
	virtual void	ClearHoldableTarget( CBaseEntity *pEntity ) = 0;
	virtual void	GetTransform( CBaseEntity *pEntity, matrix4x4 &out ) = 0;
	virtual void	EnableCollision( CBaseEntity *pEntity, int fEnable ) = 0;
	virtual void	MakeKinematic( CBaseEntity *pEntity, int fEnable ) = 0;
	virtual void	UpdateVehicle( CBaseEntity *pObject ) = 0;
	virtual int		FLoadTree( char *szMapName ) = 0;
	virtual int		CheckBINFile( char *szMapName ) = 0;
	virtual int		BuildCollisionTree( char *szMapName ) = 0;
	virtual bool	UpdateEntityTransform( CBaseEntity *pEntity ) = 0;
	virtual void	UpdateEntityAABB( CBaseEntity *pEntity ) = 0;
	virtual bool	UpdateActorPos( CBaseEntity *pEntity ) = 0;
	virtual void	SetupWorld( void ) = 0;	
	virtual void	FreeWorld( void ) = 0;
	virtual void	DebugDraw( void ) = 0;
	virtual void	DrawPSpeeds( void ) = 0;
	virtual void	TeleportCharacter( CBaseEntity *pEntity ) = 0;
	virtual void	TeleportActor( CBaseEntity *pEntity ) = 0;
	virtual void	MoveCharacter( CBaseEntity *pEntity ) = 0;
	virtual void	MoveKinematic( CBaseEntity *pEntity ) = 0;
	virtual void	SweepTest( CBaseEntity *pTouch, const Vector &start, const Vector &mins, const Vector &maxs, const Vector &end, struct trace_s *tr ) = 0;
	virtual void	SweepEntity( CBaseEntity *pEntity, const Vector &start, const Vector &end, struct gametrace_s *tr ) = 0;
	virtual bool	IsBodySleeping( CBaseEntity *pEntity ) = 0;
	virtual void	*GetCookingInterface( void ) = 0;
	virtual void	*GetPhysicInterface( void ) = 0;
};

extern void GameInitNullPhysics( void ); // shutdown simulation for some reasons
extern IPhysicLayer	*WorldPhysic;

#endif // PHYSIC_H
