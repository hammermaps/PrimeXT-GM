/*
trigger_usetool.h - zones in which a tool works
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#pragma once

class CBaseEntity;
class CBasePlayer;

// the zone for the tool the player stands in, NULL if there is none or the player looks away from its target
CBaseEntity *FindUseToolZone( CBasePlayer *player, const char *tool );
