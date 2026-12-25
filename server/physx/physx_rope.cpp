/*
physx_rope.cpp - ropes as chains of capsules with spherical joints
Copyright (C) 2026 PrimeXT contributors

SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "physx_impl.h"
#include "collision_filter_data.h"
#include <PxPhysicsAPI.h>
#include <algorithm>

using namespace physx;

namespace
{
constexpr float ROPE_RADIUS = 1.5f;
constexpr float LINK_MASS = 2.0f;
constexpr float LOADED_MASS = 16.0f;	// the link the player hangs on

PxVec3 Vec( const Vector &v ) { return PxVec3( v.x, v.y, v.z ); }
}

int CPhysicPhysX::CreateRope( const Vector *points, const Vector *velocities, const float *lengths, int count )
{
	if( !m_pScene || count < 2 )
		return 0;

	CollisionFilterData filterData;
	filterData.SetRopeFlag( true );

	Rope rope;
	PxRigidDynamic *pParent = nullptr;
	float parentHalf = 0.0f;

	for( int i = 0; i + 1 < count; i++ )
	{
		const float half = std::max( lengths[i] * 0.5f, ROPE_RADIUS );
		PxVec3 axis = Vec( points[i + 1] - points[i] );
		if( axis.normalize() <= 0.001f )
			axis = PxVec3( 0.0f, 0.0f, -1.0f );

		// a capsule lies along its x axis
		const PxTransform pose( Vec( points[i] ) + axis * half, PxShortestRotation( PxVec3( 1.0f, 0.0f, 0.0f ), axis ));
		PxRigidDynamic *pBody = m_pPhysics->createRigidDynamic( pose );
		PxShape *pShape = pBody ? PxRigidActorExt::createExclusiveShape( *pBody,
			PxCapsuleGeometry( ROPE_RADIUS, std::max( half - ROPE_RADIUS, 0.1f )), *m_pDefaultMaterial ) : nullptr;
		if( !pShape )
		{
			if( pBody )
				pBody->release();
			break;
		}

		pShape->setSimulationFilterData( filterData.ToNativeType( ));
		pShape->setFlag( PxShapeFlag::eSCENE_QUERY_SHAPE, false );	// traces and wheels pass
		PxRigidBodyExt::setMassAndUpdateInertia( *pBody, LINK_MASS );

		pBody->userData = nullptr;
		pBody->setName( "rope" );
		pBody->setSolverIterationCounts( 32, 8 );
		pBody->setLinearDamping( 0.2f );
		pBody->setAngularDamping( 2.0f );
		pBody->setMaxDepenetrationVelocity( 100.0f );
		pBody->setRigidBodyFlag( PxRigidBodyFlag::eENABLE_CCD, true );
		if( velocities )
			pBody->setLinearVelocity( Vec( velocities[i + 1] ));
		m_pScene->addActor( *pBody );

		// the first one hangs on the world
		const PxTransform parentFrame = pParent ? PxTransform( PxVec3( parentHalf, 0.0f, 0.0f )) : PxTransform( Vec( points[0] ));
		PxSphericalJoint *pJoint = PxSphericalJointCreate( *m_pPhysics, pParent, parentFrame, pBody, PxTransform( PxVec3( -half, 0.0f, 0.0f )));
		if( pJoint )
		{
			pJoint->setConstraintFlag( PxConstraintFlag::ePROJECTION, true );
			pJoint->setProjectionLinearTolerance( 1.0f );
			rope.joints.push_back( pJoint );
		}

		rope.links.push_back( pBody );
		rope.halves.push_back( half );
		pParent = pBody;
		parentHalf = half;
	}

	if( rope.links.empty( ))
		return 0;

	const int id = ++m_iLastRope;
	m_ropes[id] = rope;
	return id;
}

void CPhysicPhysX::ReleaseRope( Rope &rope )
{
	for( PxSphericalJoint *pJoint : rope.joints )
		pJoint->release();
	for( PxRigidDynamic *pBody : rope.links )
		pBody->release();
}

void CPhysicPhysX::RemoveRope( int id )
{
	auto it = m_ropes.find( id );
	if( it == m_ropes.end( ))
		return;

	ReleaseRope( it->second );
	m_ropes.erase( it );
}

void CPhysicPhysX::ClearRopes()
{
	for( auto &entry : m_ropes )
		ReleaseRope( entry.second );
	m_ropes.clear();
}

// points[0] is the anchor, it is not touched
bool CPhysicPhysX::GetRopeState( int id, Vector *points, Vector *velocities, int count )
{
	auto it = m_ropes.find( id );
	if( it == m_ropes.end( ))
		return false;

	const Rope &rope = it->second;
	for( int i = 0; i < (int)rope.links.size() && i + 1 < count; i++ )
	{
		const PxTransform pose = rope.links[i]->getGlobalPose();
		const PxVec3 end = pose.transform( PxVec3( rope.halves[i], 0.0f, 0.0f ));
		const PxVec3 velocity = rope.links[i]->getLinearVelocity();
		points[i + 1] = Vector( end.x, end.y, end.z );
		velocities[i + 1] = Vector( velocity.x, velocity.y, velocity.z );
	}
	return true;
}

void CPhysicPhysX::SetRopeAnchor( int id, const Vector &anchor )
{
	auto it = m_ropes.find( id );
	if( it == m_ropes.end() || it->second.joints.empty( ))
		return;

	PxSphericalJoint *pJoint = it->second.joints.front();
	if(( pJoint->getLocalPose( PxJointActorIndex::eACTOR0 ).p - Vec( anchor )).magnitudeSquared() < 0.01f )
		return;

	pJoint->setLocalPose( PxJointActorIndex::eACTOR0, PxTransform( Vec( anchor )));
	for( PxRigidDynamic *pBody : it->second.links )
		pBody->wakeUp();
}

// point is the number of the sample, the link above it is pushed
void CPhysicPhysX::PushRope( int id, int point, const Vector &velocityChange )
{
	auto it = m_ropes.find( id );
	if( it == m_ropes.end( ))
		return;

	const int link = std::min( std::max( point - 1, 0 ), (int)it->second.links.size() - 1 );
	it->second.links[link]->addForce( Vec( velocityChange ), PxForceMode::eVELOCITY_CHANGE );
}

// a player hanging at a point, -1 for nobody
void CPhysicPhysX::SetRopeLoad( int id, int point )
{
	auto it = m_ropes.find( id );
	if( it == m_ropes.end( ))
		return;

	Rope &rope = it->second;
	const int link = point < 0 ? -1 : std::min( std::max( point - 1, 0 ), (int)rope.links.size() - 1 );
	if( link == rope.loaded )
		return;

	if( rope.loaded >= 0 )
		PxRigidBodyExt::setMassAndUpdateInertia( *rope.links[rope.loaded], LINK_MASS );
	if( link >= 0 )
		PxRigidBodyExt::setMassAndUpdateInertia( *rope.links[link], LOADED_MASS );
	rope.loaded = link;
}
