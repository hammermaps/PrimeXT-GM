/*
monster_info.h - name and health of what the player looks at
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#pragma once

class CBasePlayer;

void MonsterInfo_RegisterCvars( void );
void MonsterInfo_Update( CBasePlayer *pPlayer );
