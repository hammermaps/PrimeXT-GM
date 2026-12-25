/*
collision_filter_data.h - part of PhysX physics engine implementation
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

#pragma once
#include <PxConfig.h>
#include <PxPhysicsAPI.h>

class CollisionFilterData
{
public:
	CollisionFilterData();
	CollisionFilterData(const physx::PxFilterData &data);

	bool HasConveyorFlag() const;
	void SetConveyorFlag(bool state);

	// small parts, they don't collide with each other and with monsters
	bool HasDebrisFlag() const { return m_debrisFlag; }
	void SetDebrisFlag(bool state) { m_debrisFlag = state; }
	bool HasMonsterFlag() const { return m_monsterFlag; }
	void SetMonsterFlag(bool state) { m_monsterFlag = state; }
	bool HasCharacterFlag() const { return m_characterFlag; }
	void SetCharacterFlag(bool state) { m_characterFlag = state; }
	bool HasVehicleFlag() const { return m_vehicleFlag; }
	void SetVehicleFlag(bool state) { m_vehicleFlag = state; }

	bool HasRopeFlag() const { return m_ropeFlag; }
	void SetRopeFlag(bool state) { m_ropeFlag = state; }

	physx::PxFilterData ToNativeType() const;

private:
	bool m_conveyorFlag;
	bool m_debrisFlag;
	bool m_monsterFlag;
	bool m_characterFlag;
	bool m_vehicleFlag;
	bool m_ropeFlag;
};
