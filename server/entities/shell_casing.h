/*
shell_casing.h - ejected shells as PhysX bodies
Copyright (C) 2026 PrimeXT contributors

SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once

// false: the caller has to show the shell as an effect of the client
bool UTIL_ThrowPhysicsShell( const Vector &origin, const Vector &velocity, float yaw, int modelIndex, int soundType );
void PrecacheShellCasings( void );
