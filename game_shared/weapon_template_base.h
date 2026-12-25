/*
weapon_template_base.h - the usual weapons in the format of the weapon templates
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once
#include <string>

// JSON text, nullptr if the weapon cannot be described by a template
const char *WeaponTemplate_Base( const std::string &weapon );
