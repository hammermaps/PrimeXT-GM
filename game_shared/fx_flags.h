/*
fx_flags.h - flags and units of effect messages
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once

// message "Smoke"
#define SMOKE_FL_DIRECTED		(1<<0)	// a direction follows
#define SMOKE_FL_FADE			(1<<1)	// becomes transparent until its end
#define SMOKE_FL_SCALE_SPEED	(1<<2)	// the growth follows
#define SMOKE_SCALE_UNIT		100.0f

// message "BreakModel"
#define BREAKMODEL_SCALE_UNIT	100.0f
