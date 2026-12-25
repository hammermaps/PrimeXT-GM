/*
monster_info.h - name and health of what the player looks at
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once

class CBasePlayer;

void MonsterInfo_RegisterCvars( void );
void MonsterInfo_Update( CBasePlayer *pPlayer );
