/*
 * Attacks of the weapons that are described by templates/weapons.json
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "base_game_event.h"

void TemplateWeapon_RunFrame();	// shells that are ejected some time after the shot
void TemplateWeapon_NewMap();

class CTemplateWeaponEvent : public CBaseGameEvent
{
public:
	CTemplateWeaponEvent( event_args_t *args ) : CBaseGameEvent( args ) {}
	void Execute();
};
