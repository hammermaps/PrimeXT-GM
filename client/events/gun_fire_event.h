/*
 * Shots of the guns in weapons/gun.h and swings of the weapons in weapons/melee.h
 * Copyright (C) 2026 PrimeXT contributors
 * Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
 * Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
 * SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
 */
#pragma once
#include "base_game_event.h"

class CGunFireEvent : public CBaseGameEvent
{
public:
	CGunFireEvent( event_args_t *args ) : CBaseGameEvent( args ) {}
	void Execute();
};

class CAlienWeaponEvent : public CBaseGameEvent
{
public:
	CAlienWeaponEvent( event_args_t *args ) : CBaseGameEvent( args ) {}
	void Execute();
};

class CMeleeSwingEvent : public CBaseGameEvent
{
public:
	CMeleeSwingEvent( event_args_t *args ) : CBaseGameEvent( args ) {}
	void Execute();
};
