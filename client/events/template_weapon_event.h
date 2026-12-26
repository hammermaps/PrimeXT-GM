/*
 * Attacks of the weapons that are described by templates/weapons.json
 * Copyright (C) 2026 PrimeXT contributors
 * Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
 * Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
 * SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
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
