/*
gl_gpu_timer.h - GPU time per render pass
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once

// Measures with timestamps, so scopes can be nested: time spent in an inner
// scope doesn't count for the outer one. Costs nothing unless r_speeds is 8.
class CGpuTimerScope
{
public:
	explicit CGpuTimerScope( const char *name );	// name must be a string literal
	~CGpuTimerScope();
	CGpuTimerScope( const CGpuTimerScope & ) = delete;
	CGpuTimerScope &operator=( const CGpuTimerScope & ) = delete;

private:
	const char	*m_szPrevious;
	bool	m_bActive;
};

void R_GpuTimerBeginFrame( void );
void R_GpuTimerEndFrame( void );
void R_GpuTimerPrint( void );	// fills the r_speeds message
void R_GpuTimerInit( void );
