/*
physx_vehicle.cpp - a drivable vehicle: a rigid body on four sprung rays
Copyright (C) 2026 PrimeXT contributors

SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "physx_impl.h"
#include "collision_filter_data.h"
#include <PxPhysicsAPI.h>

using namespace physx;

namespace
{
constexpr float WHEEL_TRAVEL = 24.0f;	// how far a wheel hangs down
constexpr float SPRING_SAG = 12.0f;		// compression that doubles the carried weight
constexpr float BRAKE_DECELERATION = 500.0f;
constexpr float STEER_RATE = 1.5f;		// radians per second at full speed
constexpr float FULL_STEER_SPEED = 200.0f;
constexpr float SIDE_GRIP = 8.0f;
constexpr float UPRIGHT_PULL = 4.0f;

// wheels look past the own body, characters and triggers
class CWheelFilter : public PxQueryFilterCallback
{
public:
	explicit CWheelFilter( const PxRigidActor *pOwn ) : m_pOwn( pOwn ) {}

	PxQueryHitType::Enum preFilter( const PxFilterData &, const PxShape *pShape, const PxRigidActor *pActor, PxHitFlags & ) override
	{
		if( pActor == m_pOwn || pShape->getFlags() & PxShapeFlag::eTRIGGER_SHAPE )
			return PxQueryHitType::eNONE;

		if( CollisionFilterData( pShape->getSimulationFilterData( )).HasCharacterFlag( ))
			return PxQueryHitType::eNONE;

		return PxQueryHitType::eBLOCK;
	}

	PxQueryHitType::Enum postFilter( const PxFilterData &, const PxQueryHit & ) override
	{
		return PxQueryHitType::eBLOCK;
	}

private:
	const PxRigidActor *m_pOwn;
};

PxTransform PoseFrom( const Vector &origin, const Vector &angles )
{
	float mat[16];
	matrix4x4( origin, angles, 1.0f ).CopyToArray( mat );
	return PxTransform( PxMat44( mat ));
}
}

int CPhysicPhysX::CreateRaycastVehicle( const vehicle_setup_t &setup )
{
	if( !m_pScene )
		return 0;

	// the box leaves room below for the wheels to take steps and slopes
	Vector mins = setup.mins;
	Vector maxs = setup.maxs;
	mins.z = Q_max( mins.z, 14.0f - setup.rideHeight );
	maxs.z = Q_max( maxs.z, mins.z + 16.0f );

	const Vector center = ( mins + maxs ) * 0.5f;
	const Vector half = ( maxs - mins ) * 0.5f;

	PxRigidDynamic *pBody = m_pPhysics->createRigidDynamic( PoseFrom( setup.origin, setup.angles ));
	if( !pBody )
		return 0;

	PxShape *pShape = PxRigidActorExt::createExclusiveShape( *pBody, PxBoxGeometry( half.x, half.y, half.z ), *m_pDefaultMaterial );
	if( !pShape )
	{
		pBody->release();
		return 0;
	}

	CollisionFilterData filterData;
	filterData.SetVehicleFlag( true );
	pShape->setSimulationFilterData( filterData.ToNativeType( ));
	pShape->setLocalPose( PxTransform( PxVec3( center.x, center.y, center.z )));

	// a low center of mass keeps it on its wheels
	const PxVec3 massCenter( center.x, center.y, mins.z );
	PxRigidBodyExt::updateMassAndInertia( *pBody, m_flVehicleDensity, &massCenter );

	pBody->userData = nullptr;
	pBody->setName( "vehicle" );
	pBody->setSolverIterationCounts( 8 );
	pBody->setRigidBodyFlag( PxRigidBodyFlag::eENABLE_CCD, true );
	pBody->setAngularDamping( 0.5f );
	pBody->setMaxLinearVelocity( CVAR_GET_FLOAT( "sv_maxvelocity" ));
	m_pScene->addActor( *pBody );

	Vehicle vehicle;
	vehicle.body = pBody;
	vehicle.setup = setup;
	vehicle.wheelHeight = mins.z + 4.0f;

	for( int i = 0; i < 4; i++ )
	{
		vehicle.wheels[i].x = center.x + (( i & 1 ) ? 0.76f : -0.76f ) * half.x;
		vehicle.wheels[i].y = center.y + (( i & 2 ) ? 0.9f : -0.9f ) * half.y;
		vehicle.wheels[i].z = vehicle.wheelHeight;
	}

	const int id = ++m_iLastVehicle;
	m_vehicles[id] = vehicle;
	return id;
}

void CPhysicPhysX::RemoveRaycastVehicle( int id )
{
	auto it = m_vehicles.find( id );
	if( it == m_vehicles.end( ))
		return;

	it->second.body->release();
	m_vehicles.erase( it );
}

void CPhysicPhysX::ClearVehicles()
{
	for( auto &entry : m_vehicles )
		entry.second.body->release();
	m_vehicles.clear();
}

void CPhysicPhysX::SetVehicleInput( int id, float throttle, float steer )
{
	auto it = m_vehicles.find( id );
	if( it == m_vehicles.end( ))
		return;

	it->second.throttle = bound( -1.0f, throttle, 1.0f );
	it->second.steer = bound( -1.0f, steer, 1.0f );
	if( throttle != 0.0f || steer != 0.0f )
		it->second.body->wakeUp();
}

void CPhysicPhysX::SetVehiclePose( int id, const Vector &origin, const Vector &angles, float keepVelocity )
{
	auto it = m_vehicles.find( id );
	if( it == m_vehicles.end( ))
		return;

	PxRigidDynamic *pBody = it->second.body;
	pBody->setGlobalPose( PoseFrom( origin, angles ));
	pBody->setLinearVelocity( pBody->getLinearVelocity() * keepVelocity );
	pBody->setAngularVelocity( pBody->getAngularVelocity() * keepVelocity );
}

bool CPhysicPhysX::GetVehicleState( int id, Vector &origin, Vector &angles, float &speed )
{
	auto it = m_vehicles.find( id );
	if( it == m_vehicles.end( ))
		return false;

	const PxRigidDynamic *pBody = it->second.body;
	const PxTransform pose = pBody->getGlobalPose();
	matrix4x4 m( PxMat44( pose ).front( ));

	origin = m.GetOrigin();
	angles = m.GetAngles();
	speed = pBody->getLinearVelocity().dot( pose.q.rotate( PxVec3( -1.0f, 0.0f, 0.0f )));	// the nose is at -X
	return true;
}

// once for every simulation step: forces last no longer
void CPhysicPhysX::StepVehicles( float dt )
{
	const float gravity = -m_pScene->getGravity().z;

	for( auto &entry : m_vehicles )
	{
		Vehicle &vehicle = entry.second;
		PxRigidDynamic *pBody = vehicle.body;

		if( pBody->isSleeping( ))
			continue;

		const PxTransform pose = pBody->getGlobalPose();
		const PxVec3 up = pose.q.rotate( PxVec3( 0.0f, 0.0f, 1.0f ));
		const float restLength = vehicle.wheelHeight + vehicle.setup.rideHeight;
		const float share = pBody->getMass() * gravity * 0.25f;	// weight on one wheel
		const float stiffness = share / SPRING_SAG;
		const float damping = 1.4f * sqrtf( stiffness * pBody->getMass() * 0.25f );
		CWheelFilter filter( pBody );
		PxQueryFilterData queryData( PxQueryFlag::eSTATIC | PxQueryFlag::eDYNAMIC | PxQueryFlag::ePREFILTER );
		int grounded = 0;

		for( const Vector &wheel : vehicle.wheels )
		{
			const PxVec3 start = pose.transform( PxVec3( wheel.x, wheel.y, wheel.z ));
			PxRaycastBuffer hit;

			if( !m_pScene->raycast( start, -up, restLength + WHEEL_TRAVEL, hit, PxHitFlag::eDEFAULT, queryData, &filter ) || !hit.hasBlock )
				continue;

			const float compression = restLength - hit.block.distance;
			const float velocity = PxRigidBodyExt::getVelocityAtPos( *pBody, start ).dot( up );
			const float force = bound( 0.0f, share + stiffness * compression - damping * velocity, share * 3.0f );

			PxRigidBodyExt::addForceAtPos( *pBody, up * force, start );
			grounded++;
		}

		PxVec3 spin = pBody->getAngularVelocity();

		// a mild pull back onto the wheels
		spin += up.cross( PxVec3( 0.0f, 0.0f, 1.0f )) * ( UPRIGHT_PULL * dt );

		if( grounded >= 2 )
		{
			const vehicle_setup_t &setup = vehicle.setup;
			const PxVec3 forward = pose.q.rotate( PxVec3( -1.0f, 0.0f, 0.0f ));
			const PxVec3 side = up.cross( forward );
			PxVec3 velocity = pBody->getLinearVelocity();
			const float speed = velocity.dot( forward );
			float newSpeed = speed;

			if( vehicle.throttle > 0.0f )
			{
				if( speed < -10.0f )
					newSpeed += BRAKE_DECELERATION * dt;
				else if( speed < setup.maxSpeed )
					newSpeed = Q_min( speed + setup.acceleration * dt, setup.maxSpeed );
			}
			else if( vehicle.throttle < 0.0f )
			{
				if( speed > 10.0f )
					newSpeed -= BRAKE_DECELERATION * dt;
				else if( speed > -setup.reverseSpeed )
					newSpeed = Q_max( speed - setup.acceleration * dt, -setup.reverseSpeed );
			}
			else
			{
				const float brake = ( vehicle.occupied ? setup.deceleration : BRAKE_DECELERATION ) * dt;
				newSpeed = speed > 0.0f ? Q_max( speed - brake, 0.0f ) : Q_min( speed + brake, 0.0f );
			}

			velocity += forward * ( newSpeed - speed );
			velocity -= side * ( velocity.dot( side ) * Q_min( 1.0f, SIDE_GRIP * dt ));
			pBody->setLinearVelocity( velocity );

			const float turn = vehicle.steer * STEER_RATE * bound( -1.0f, newSpeed / FULL_STEER_SPEED, 1.0f );
			spin += up * (( turn - spin.dot( up )) * Q_min( 1.0f, SIDE_GRIP * dt ));
		}

		pBody->setAngularVelocity( spin );
	}
}

void CPhysicPhysX::SetVehicleOccupied( int id, bool occupied )
{
	auto it = m_vehicles.find( id );
	if( it == m_vehicles.end( ))
		return;

	it->second.occupied = occupied;
	it->second.body->wakeUp();
}
