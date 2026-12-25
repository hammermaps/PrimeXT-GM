/*
collision_filter_data.cpp - part of PhysX physics engine implementation
Copyright (C) 2023 SNMetamorph

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/

#include "collision_filter_data.h"

using namespace physx;

enum ColllisionFlags : PxU32
{
	ConveyorActor = (1 << 0),
	DebrisActor = (1 << 1),
	MonsterActor = (1 << 2),
	CharacterActor = (1 << 3),
	VehicleActor = (1 << 4),
	RopeActor = (1 << 5),
};

CollisionFilterData::CollisionFilterData() :
	m_conveyorFlag(false),
	m_debrisFlag(false),
	m_monsterFlag(false),
	m_characterFlag(false),
	m_vehicleFlag(false),
	m_ropeFlag(false)
{
}

CollisionFilterData::CollisionFilterData(const physx::PxFilterData &data)
{
	m_conveyorFlag = data.word0 & ColllisionFlags::ConveyorActor;
	m_debrisFlag = data.word0 & ColllisionFlags::DebrisActor;
	m_monsterFlag = data.word0 & ColllisionFlags::MonsterActor;
	m_characterFlag = data.word0 & ColllisionFlags::CharacterActor;
	m_vehicleFlag = data.word0 & ColllisionFlags::VehicleActor;
	m_ropeFlag = data.word0 & ColllisionFlags::RopeActor;
}

bool CollisionFilterData::HasConveyorFlag() const
{
	return m_conveyorFlag;
}

void CollisionFilterData::SetConveyorFlag(bool state)
{
	m_conveyorFlag = state;
}

PxFilterData CollisionFilterData::ToNativeType() const
{
	PxFilterData filterData;
	filterData.word0 |= m_conveyorFlag ? ColllisionFlags::ConveyorActor : 0;
	filterData.word0 |= m_debrisFlag ? ColllisionFlags::DebrisActor : 0;
	filterData.word0 |= m_monsterFlag ? ColllisionFlags::MonsterActor : 0;
	filterData.word0 |= m_characterFlag ? ColllisionFlags::CharacterActor : 0;
	filterData.word0 |= m_vehicleFlag ? ColllisionFlags::VehicleActor : 0;
	filterData.word0 |= m_ropeFlag ? ColllisionFlags::RopeActor : 0;
	return filterData;
}
