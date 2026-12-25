/*
 * Shots of the guns in weapons/gun.h and swings of the weapons in weapons/melee.h
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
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
