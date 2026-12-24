/*
gl_gpu_timer.cpp - GPU time per render pass
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "gl_gpu_timer.h"
#include "gl_export.h"
#include "gl_local.h"
#include "gl_cvars.h"
#include <stdint.h>
#include <string.h>

#define GPU_TIMER_FRAMES	4	// results arrive a few frames later, waiting for them would stall
#define GPU_TIMER_MARKS	512
#define GPU_TIMER_PASSES	32
#define GPU_TIMER_SMOOTH	0.05

struct gpu_frame_t
{
	GLuint		queries[GPU_TIMER_MARKS];
	const char	*names[GPU_TIMER_MARKS];
	int		count;
};

struct gpu_pass_t
{
	const char	*name;
	double		current;
	double		average;	// milliseconds
};

static gpu_frame_t	s_frames[GPU_TIMER_FRAMES];
static gpu_pass_t	s_passes[GPU_TIMER_PASSES];
static int	s_numPasses;
static int	s_frame;
static bool	s_active;
static bool	s_created;
static bool	s_hasAverage;
static const char	*s_current;

static void R_GpuTimerMark( const char *name )
{
	gpu_frame_t &frame = s_frames[s_frame];
	s_current = name;
	// the last query is reserved for the end of the frame
	if( frame.count >= GPU_TIMER_MARKS - ( name ? 1 : 0 ))
		return;
	frame.names[frame.count] = name;
	pglQueryCounter( frame.queries[frame.count++], GL_TIMESTAMP );
}

static gpu_pass_t *R_GpuTimerFindPass( const char *name )
{
	for( int i = 0; i < s_numPasses; i++ )
	{
		if( !strcmp( s_passes[i].name, name ))
			return &s_passes[i];
	}
	if( s_numPasses >= GPU_TIMER_PASSES )
		return NULL;
	gpu_pass_t *pass = &s_passes[s_numPasses++];
	pass->name = name;
	pass->current = pass->average = 0.0;
	return pass;
}

static void R_GpuTimerCollect( gpu_frame_t &frame )
{
	if( frame.count < 2 )
		return;

	GLuint available = 0;
	pglGetQueryObjectuivARB( frame.queries[frame.count - 1], GL_QUERY_RESULT_AVAILABLE_ARB, &available );
	if( !available )
		return; // skip this frame

	for( int i = 0; i < s_numPasses; i++ )
		s_passes[i].current = 0.0;

	uint64_t last = 0;
	pglGetQueryObjectui64v( frame.queries[0], GL_QUERY_RESULT_ARB, &last );
	for( int i = 1; i < frame.count; i++ )
	{
		uint64_t now = 0;
		pglGetQueryObjectui64v( frame.queries[i], GL_QUERY_RESULT_ARB, &now );
		gpu_pass_t *pass = R_GpuTimerFindPass( frame.names[i - 1] );
		if( pass && now > last )
			pass->current += ( now - last ) * 1e-6;
		last = now;
	}

	for( int i = 0; i < s_numPasses; i++ )
	{
		gpu_pass_t &pass = s_passes[i];
		if( !s_hasAverage )
			pass.average = pass.current;
		else pass.average += ( pass.current - pass.average ) * GPU_TIMER_SMOOTH;
	}
	s_hasAverage = true;
}

void R_GpuTimerBeginFrame( void )
{
	s_active = false;
	if( (int)r_speeds->value != 8 || !pglQueryCounter || !pglGetQueryObjectui64v || !pglGenQueriesARB )
	{
		s_hasAverage = false;
		s_numPasses = 0;
		for( gpu_frame_t &frame : s_frames )
			frame.count = 0;
		return;
	}

	if( !s_created )
	{
		for( gpu_frame_t &frame : s_frames )
			pglGenQueriesARB( GPU_TIMER_MARKS, frame.queries );
		s_created = true;
	}

	s_frame = ( s_frame + 1 ) % GPU_TIMER_FRAMES;
	R_GpuTimerCollect( s_frames[s_frame] );
	s_frames[s_frame].count = 0;
	s_active = true;
	R_GpuTimerMark( "other" );
}

void R_GpuTimerEndFrame( void )
{
	if( !s_active )
		return;
	R_GpuTimerMark( NULL );
	s_active = false;
}

void R_GpuTimerPrint( void )
{
	double total = 0.0;

	if( !pglQueryCounter )
	{
		R_Speeds_Printf( "GPU timers are not supported\n" );
		return;
	}

	R_Speeds_Printf( "GPU time, ms\n" );
	for( int i = 0; i < s_numPasses; i++ )
	{
		R_Speeds_Printf( "%6.2f %s\n", s_passes[i].average, s_passes[i].name );
		total += s_passes[i].average;
	}
	R_Speeds_Printf( "%6.2f total (%d x %d)\n", total, glState.width, glState.height );
}

static void R_GpuTimes_f( void )
{
	double total = 0.0;

	if( (int)r_speeds->value != 8 )
	{
		Msg( "set r_speeds 8 first\n" );
		return;
	}
	for( int i = 0; i < s_numPasses; i++ )
	{
		Msg( "gpu %-12s %7.3f ms\n", s_passes[i].name, s_passes[i].average );
		total += s_passes[i].average;
	}
	Msg( "gpu %-12s %7.3f ms (%d x %d)\n", "total", total, glState.width, glState.height );
}

void R_GpuTimerInit( void )
{
	ADD_COMMAND( "r_gputimes", R_GpuTimes_f );
}

CGpuTimerScope::CGpuTimerScope( const char *name ) : m_szPrevious( s_current ), m_bActive( s_active )
{
	if( m_bActive )
		R_GpuTimerMark( name );
}

CGpuTimerScope::~CGpuTimerScope()
{
	if( m_bActive && s_active )
		R_GpuTimerMark( m_szPrevious );
}
