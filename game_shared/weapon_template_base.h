/*
weapon_template_base.h - the usual weapons in the format of the weapon templates
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#pragma once
#include <string>

// JSON text, nullptr if the weapon cannot be described by a template
const char *WeaponTemplate_Base( const std::string &weapon );
