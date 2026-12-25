/*
trigger_usetool.h - zones in which a tool works
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once

class CBaseEntity;
class CBasePlayer;

// the zone for the tool the player stands in, NULL if there is none or the player looks away from its target
CBaseEntity *FindUseToolZone( CBasePlayer *player, const char *tool );
