//
// written by BUzer for HL: Paranoia modification
//
//		2006

#include "gl_common.h"
#include "gl_local.h"
#include "gl_sky_clouds.h"
#include "gl_shader.h"
#include "gl_cvars.h"
#include "gl_debug.h"
#include <string>

#define MAX_CLIP_VERTS	128	// skybox clip vertices

// all sides of the sky in one cubemap, it can be filtered across the edges
static struct
{
	TextureHandle	texture;
	std::string	name;	// of the first side it was made from
	bool		dirty = true;
} g_skyCube;

static const int		r_skyTexOrder[6] = { 0, 2, 1, 3, 4, 5 };

static const Vector	skyclip[6] = 
{
Vector(  1,  1,  0 ),
Vector(  1, -1,  0 ),
Vector(  0, -1,  1 ),
Vector(  0,  1,  1 ),
Vector(  1,  0,  1 ),
Vector( -1,  0,  1 ) 
};

// 1 = s, 2 = t, 3 = 2048
static const int st_to_vec[6][3] =
{
{  3, -1,  2 },
{ -3,  1,  2 },
{  1,  3,  2 },
{ -1, -3,  2 },
{ -2, -1,  3 },  // 0 degrees yaw, look straight up
{  2, -1, -3 }   // look straight down
};

// s = [0]/[2], t = [1]/[2]
static const int vec_to_st[6][3] =
{
{ -2,  3,  1 },
{  2,  3, -1 },
{  1,  3,  2 },
{ -1,  3, -2 },
{ -2, -1,  3 },
{ -2,  1, -3 }
};

static void DrawSkyPolygon( int nump, Vector vecs[] )
{
	int	i, j, axis;
	float	s, t, dv;
	Vector	v, av;

	// decide which face it maps to
	v = g_vecZero;

	for( i = 0; i < nump; i++ )
		v += vecs[i];

	av[0] = fabs( v[0] );
	av[1] = fabs( v[1] );
	av[2] = fabs( v[2] );

	if( av[0] > av[1] && av[0] > av[2] )
		axis = (v[0] < 0) ? 1 : 0;
	else if( av[1] > av[2] && av[1] > av[0] )
		axis = (v[1] < 0) ? 3 : 2;
	else axis = (v[2] < 0) ? 5 : 4;

	// project new texture coords
	for( i = 0; i < nump; i++ )
	{
		j = vec_to_st[axis][2];
		dv = (j > 0) ? (vecs[i])[j-1] : -(vecs[i])[-j-1];

		j = vec_to_st[axis][0];
		s = (j < 0) ? -vecs[i][-j-1] / dv : (vecs[i])[j-1] / dv;

		j = vec_to_st[axis][1];
		t = (j < 0) ? -(vecs[i])[-j-1] / dv : (vecs[i])[j-1] / dv;

		if( s < RI->view.skyMins[0][axis] ) RI->view.skyMins[0][axis] = s;
		if( t < RI->view.skyMins[1][axis] ) RI->view.skyMins[1][axis] = t;
		if( s > RI->view.skyMaxs[0][axis] ) RI->view.skyMaxs[0][axis] = s;
		if( t > RI->view.skyMaxs[1][axis] ) RI->view.skyMaxs[1][axis] = t;
	}
}

/*
==============
ClipSkyPolygon
==============
*/
static void ClipSkyPolygon( int nump, Vector vecs[], int stage )
{
	bool	front, back;
	float	dists[MAX_CLIP_VERTS + 1];
	int	sides[MAX_CLIP_VERTS + 1];
	Vector	newv[2][MAX_CLIP_VERTS + 1];
	int	newc[2];
	float	d, e;
	int	i;

	if( nump > MAX_CLIP_VERTS )
		HOST_ERROR( "ClipSkyPolygon: MAX_CLIP_VERTS\n" );
loc1:
	if( stage == 6 )
	{	
		// fully clipped, so draw it
		DrawSkyPolygon( nump, vecs );
		return;
	}

	front = back = false;
	const Vector &norm = skyclip[stage];

	for( i = 0; i < nump; i++ )
	{
		d = DotProduct( vecs[i], norm );
		if( d > ON_EPSILON )
		{
			front = true;
			sides[i] = SIDE_FRONT;
		}
		else if( d < -ON_EPSILON )
		{
			back = true;
			sides[i] = SIDE_BACK;
		}
		else
		{
			sides[i] = SIDE_ON;
		}
		dists[i] = d;
	}

	if( !front || !back )
	{	
		// not clipped
		stage++;
		goto loc1;
	}

	// clip it
	sides[i] = sides[0];
	dists[i] = dists[0];
	vecs[i] = vecs[0];
	newc[0] = newc[1] = 0;

	for( i = 0; i < nump; i++ )
	{
		switch( sides[i] )
		{
		case SIDE_FRONT:
			newv[0][newc[0]] = vecs[i];
			newc[0]++;
			break;
		case SIDE_BACK:
			newv[1][newc[1]] = vecs[i];
			newc[1]++;
			break;
		case SIDE_ON:
			newv[0][newc[0]] = vecs[i];
			newc[0]++;
			newv[1][newc[1]] = vecs[i];
			newc[1]++;
			break;
		}

		if( sides[i] == SIDE_ON || sides[i+1] == SIDE_ON || sides[i+1] == sides[i] )
			continue;

		d = dists[i] / ( dists[i] - dists[i+1] );

		for( int j = 0; j < 3; j++ )
		{
			e = (vecs[i])[j] + d * ( (vecs[i+1])[j] - (vecs[i])[j] );
			newv[0][newc[0]][j] = e;
			newv[1][newc[1]][j] = e;
		}
		newc[0]++;
		newc[1]++;
	}

	// continue
	ClipSkyPolygon( newc[0], newv[0], stage + 1 );
	ClipSkyPolygon( newc[1], newv[1], stage + 1 );
}

static void MakeSkyVec( float s, float t, int axis )
{
	int	j, k, farclip;
	Vector	v, b;

	farclip = RI->view.farClip;

	b[0] = s * (farclip >> 1);
	b[1] = t * (farclip >> 1);
	b[2] = (farclip >> 1);

	for( j = 0; j < 3; j++ )
	{
		k = st_to_vec[axis][j];
		v[j] = (k < 0) ? -b[-k-1] : b[k-1];
		v[j] += GetVieworg()[j];
	}

	// the textures are clamped to their edge
	s = bound( 0.0f, ( s + 1.0f ) * 0.5f, 1.0f );
	t = bound( 0.0f, ( t + 1.0f ) * 0.5f, 1.0f );

	t = 1.0f - t;

	pglTexCoord2f( s, t );
	pglVertex3fv( v );
}

/*
=================
R_AddSkyBoxSurface
=================
*/
void R_AddSkyBoxSurface( msurface_t *fa )
{
	Vector verts[MAX_CLIP_VERTS];

	// calculate vertex values for sky box
	for( glpoly_t *p = fa->polys; p; p = p->next )
	{
		if( p->numverts >= MAX_CLIP_VERTS )
			HOST_ERROR( "R_AddSkyBoxSurface: numverts >= MAX_CLIP_VERTS\n" );

		for( int i = 0; i < p->numverts; i++ )
		{
			verts[i][0] = p->verts[i][0] - GetVieworg().x;
			verts[i][1] = p->verts[i][1] - GetVieworg().y;
			verts[i][2] = p->verts[i][2] - GetVieworg().z;
                    }

		ClipSkyPolygon( p->numverts, verts, 0 );
	}
}

static void R_DrawSkyCubeFaces( TextureHandle target, int size, bool edges )
{
	// direction of the corner -1 -1 of each side, then the steps to the right and upwards (OpenGL specification)
	static const Vector faces[6][3] =
	{
	{ Vector(  1,  1,  1 ), Vector(  0,  0, -2 ), Vector(  0, -2,  0 ) },
	{ Vector( -1,  1, -1 ), Vector(  0,  0,  2 ), Vector(  0, -2,  0 ) },
	{ Vector( -1,  1, -1 ), Vector(  2,  0,  0 ), Vector(  0,  0,  2 ) },
	{ Vector( -1, -1,  1 ), Vector(  2,  0,  0 ), Vector(  0,  0, -2 ) },
	{ Vector( -1,  1,  1 ), Vector(  2,  0,  0 ), Vector(  0, -2,  0 ) },
	{ Vector(  1,  1, -1 ), Vector( -2,  0,  0 ), Vector(  0, -2,  0 ) }
	};
	static const int skySides[6] = { 0, 1, 2, 3, 4, 5 };	// the same order of axes: +x -x +y -y +z -z

	for( int face = 0; face < 6; face++ )
	{
		pglFramebufferTexture2D( GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_TEXTURE_CUBE_MAP_POSITIVE_X_ARB + face, target.GetGlHandle(), 0 );
		pglViewport( 0, 0, size, size );

		for( int i = 0; i < RI->currentshader->numUniforms; i++ )
		{
			uniform_t *u = &RI->currentshader->uniforms[i];
			if( u->type == UT_COLORMAP )
				u->SetValue( edges ? g_skyCube.texture.ToInt() : tr.skyboxTextures[r_skyTexOrder[skySides[face]]].ToInt( ));
			else if( u->type == UT_SCREENSIZEINV )
				u->SetValue( 1.0f / size, 1.0f / size );
		}

		pglBegin( GL_QUADS );
		for( int corner = 0; corner < 4; corner++ )
		{
			const float x = ( corner == 1 || corner == 2 ) ? 1.0f : 0.0f;
			const float y = ( corner >= 2 ) ? 1.0f : 0.0f;
			const Vector dir = faces[face][0] + faces[face][1] * x + faces[face][2] * y;
			if( !edges )
			{
				float st[2];
				for( int j = 0; j < 2; j++ )
				{
					const int axis = vec_to_st[skySides[face]][j];
					st[j] = (( axis < 0 ? -dir[-axis - 1] : dir[axis - 1] ) + 1.0f ) * 0.5f;
				}
				pglTexCoord3f( st[0], 1.0f - st[1], 0.0f );
			}
			else pglTexCoord3f( dir.x, dir.y, dir.z );
			pglVertex3f( x * 2.0f - 1.0f, y * 2.0f - 1.0f, 0.0f );
		}
		pglEnd();
	}
}

void R_FreeSkyCube( void )
{
	if( g_skyCube.texture.Initialized( ))
		FREE_TEXTURE( g_skyCube.texture );
	g_skyCube.texture = TextureHandle::Null();
	g_skyCube.name.clear();
	g_skyCube.dirty = true;
}

TextureHandle R_SkyCube( void )
{
	return g_skyCube.texture;
}

/*
=================
R_UpdateSkyCube

converts a new sky, the sides have hard edges between
them because each one is filtered on its own
=================
*/
void R_UpdateSkyCube( void )
{
	const char *name = tr.skyboxTextures[0].Initialized() ? gRenderfuncs.GL_TextureName( tr.skyboxTextures[0].ToInt( )) : "";
	if( !CVAR_TO_BOOL( r_sky_seamless ) || !name[0] )
	{
		if( g_skyCube.texture.Initialized( ))
			R_FreeSkyCube();
		g_skyCube.dirty = true;
		return;
	}
	if( !g_skyCube.dirty && g_skyCube.name == name )
		return;

	R_FreeSkyCube();
	g_skyCube.dirty = false;	// don't try it again in each frame
	g_skyCube.name = name;

	int size = 1;
	for( int i = 0; i < 6; i++ )
		size = Q_max( size, (int)Q_max( tr.skyboxTextures[i].GetWidth(), tr.skyboxTextures[i].GetHeight( )));
	size = Q_min( size, glConfig.max_cubemap_size );

	char options[MAX_OPTIONS_LENGTH] = "";
	const word copyShader = GL_FindShader( "forward/sky_cube", "forward/sky_cube", "forward/sky_cube" );
	GL_AddShaderDirective( options, "SKY_CUBE_EDGES" );
	const word edgeShader = GL_FindShader( "forward/sky_cube", "forward/sky_cube", "forward/sky_cube", options );
	if( !copyShader || !edgeShader || !tr.skyboxCube[0] || !tr.skyboxCube[1] )
		return;

	const int flags = TF_CUBEMAP|TF_CLAMP|TF_NOMIPMAP;
	TextureHandle result = CREATE_TEXTURE( "*skycube", size, size, NULL, flags );
	g_skyCube.texture = CREATE_TEXTURE( "*skycube_sides", size, size, NULL, flags );

	const GLuint previous = glState.frameBuffer;
	GLuint buffer = 0;
	pglGenFramebuffers( 1, &buffer );
	GL_BindFBO( buffer );
	pglDrawBuffer( GL_COLOR_ATTACHMENT0_EXT );
	pglReadBuffer( GL_COLOR_ATTACHMENT0_EXT );
	pglDisable( GL_SCISSOR_TEST );
	GL_ClipPlane( false );
	GL_AlphaTest( GL_FALSE );
	GL_Blend( GL_FALSE );
	GL_DepthTest( GL_FALSE );
	GL_DepthMask( GL_FALSE );
	GL_Cull( GL_NONE );

	bool success = result.Initialized() && g_skyCube.texture.Initialized();
	if( success )
	{
		GL_BindShader( &glsl_programs[copyShader] );
		R_DrawSkyCubeFaces( g_skyCube.texture, size, false );
		success = pglCheckFramebufferStatus( GL_FRAMEBUFFER_EXT ) == GL_FRAMEBUFFER_COMPLETE_EXT;
	}
	if( success )
	{
		GL_BindShader( &glsl_programs[edgeShader] );
		R_DrawSkyCubeFaces( result, size, true );
	}

	GL_BindFBO( previous );
	pglDeleteFramebuffers( 1, &buffer );
	GL_CleanupDrawState();
	GL_DepthTest( GL_TRUE );
	GL_DepthMask( GL_TRUE );
	GL_Cull( GL_FRONT );

	if( g_skyCube.texture.Initialized( ))
		FREE_TEXTURE( g_skyCube.texture );
	g_skyCube.texture = result;
	if( success )
	{
		ALERT( at_aiconsole, "sky: %s, cubemap with %i pixels\n", name, size );
		return;
	}

	ALERT( at_warning, "sky: can't create the cubemap, drawing single sides\n" );
	if( result.Initialized( ))
		FREE_TEXTURE( result );
	g_skyCube.texture = TextureHandle::Null();
}

static void GL_DrawSkySide( int skyside )
{
	pglBegin( GL_QUADS );
		MakeSkyVec( RI->view.skyMins[0][skyside], RI->view.skyMins[1][skyside], skyside );
		MakeSkyVec( RI->view.skyMins[0][skyside], RI->view.skyMaxs[1][skyside], skyside );
		MakeSkyVec( RI->view.skyMaxs[0][skyside], RI->view.skyMaxs[1][skyside], skyside );
		MakeSkyVec( RI->view.skyMaxs[0][skyside], RI->view.skyMins[1][skyside], skyside );
	pglEnd();
}

static void GL_DrawSkySide( word hProgram, int skyside )
{
	if( hProgram <= 0 )
	{
		GL_BindShader( NULL );
		GL_Bind( GL_TEXTURE0, tr.skyboxTextures[r_skyTexOrder[skyside]] );
		GL_DrawSkySide( skyside );
		return; // old method
	}

	if( RI->currentshader != &glsl_programs[hProgram] )
	{
		// force to bind new shader
		GL_BindShader( &glsl_programs[hProgram] );
	}

	Vector sky_color = (tr.sun_light_enabled) ? tr.sun_diffuse : tr.sky_ambient * (1.0f/128.0f) * tr.diffuseFactor;
	sky_color = sky_color * tr.worldSkySun * R_SkyCloudsSunFactor();
	if( FBitSet( RI->params, RP_WATERPASS ))
		sky_color = g_vecZero;	// no sun in reflections
	Vector sky_vec = tr.sky_normal.Normalize();
	
	if (sky_vec.Length() < 0.01f) {
		// placeholder sun direction here
		sky_vec = Vector(0.f, 0.f, 1.f);
	}

	// setup specified uniforms (and texture bindings)
	glsl_program_t *shader = RI->currentshader;
	for (int i = 0; i < shader->numUniforms; i++)
	{
		uniform_t *u = &shader->uniforms[i];

		switch( u->type )
		{
		case UT_COLORMAP:
			u->SetValue( g_skyCube.texture.Initialized() ? g_skyCube.texture.ToInt() : tr.skyboxTextures[r_skyTexOrder[skyside]].ToInt() );
			break;
		case UT_LIGHTDIR:
			u->SetValue( sky_vec.x, sky_vec.y, sky_vec.z );
			break;
		case UT_LIGHTDIFFUSE:
			u->SetValue( sky_color.x, sky_color.y, sky_color.z );
			break;
		case UT_VIEWORIGIN:
			u->SetValue( GetVieworg().x, GetVieworg().y, GetVieworg().z );
			break;
		case UT_FOGPARAMS:
			u->SetValue( tr.fogColor[0], tr.fogColor[1], tr.fogColor[2], tr.fogSky * ( tr.fogHeight > 0.0f ? tr.fogDensity : tr.fogDensity * 0.5f ));
			break;
		case UT_FOGRANGE:
			u->SetValue( tr.fogStart, tr.fogHeight );
			break;
		case UT_CLOUDMAP:
			u->SetValue( R_SkyCloudsTexture().ToInt( ));
			break;
		case UT_CLOUDPARAMS:
		{
			const sky_clouds_state_t &clouds = R_SkyCloudsState();
			u->SetValue( clouds.coverage, clouds.darkness, clouds.overcast, clouds.scale );
			break;
		}
		case UT_CLOUDOFFSET:
		{
			const float *offset = R_SkyCloudsState().offset;
			u->SetValue( offset[0], offset[1], offset[2], offset[3] );
			break;
		}
		case UT_CLOUDCOLOR:
		{
			const sky_clouds_state_t &clouds = R_SkyCloudsState();
			const Vector color = clouds.tint * clouds.brightness;
			u->SetValue( color.x, color.y, color.z, clouds.horizon );
			break;
		}
		case UT_CLOUDFLASH:
		{
			const sky_clouds_state_t &clouds = R_SkyCloudsState();
			u->SetValue( clouds.flashDir.x, clouds.flashDir.y, clouds.flashDir.z, clouds.flash );
			break;
		}
		case UT_ZFAR:
			u->SetValue( RI->view.farClip );
			break;
		default:
			ALERT( at_error, "%s: unhandled uniform %s\n", RI->currentshader->name, u->name );
			break;
		}
	}

	GL_DrawSkySide( skyside );
}

/*
==============
R_DrawSkybox
==============
*/
void R_DrawSkyBox()
{
	bool	drawSun = true;
	float	fogDenstity = tr.fogDensity;
	word	hSkyShader = 0;

	if (!FBitSet( RI->view.flags, RF_SKYVISIBLE ) || tr.ignore_2d_skybox)
		return;

	GL_DEBUG_SCOPE();
	GL_DepthMask( GL_FALSE );
	GL_Blend( GL_FALSE );
	GL_AlphaTest( GL_FALSE );

	// clipplane cut the sky if drawing through mirror. Disable it
	GL_ClipPlane( false );

	if( FBitSet( RI->params, RP_SKYVIEW ) || ( FBitSet( RI->params, RP_WATERPASS ) && CVAR_TO_BOOL( cv_specular )))
		drawSun = false;

	// disable sky fogging while underwater
	if( tr.waterlevel >= 3 || FBitSet( RI->params, RP_SKYVIEW ))
		fogDenstity = 0.0f;

	// reflections show the clouds too
	const bool clouds = !FBitSet( RI->params, RP_SKYVIEW )
		&& ( R_SkyCloudsState().coverage > 0.0f || R_SkyCloudsState().overcast > 0.0f );
	if (drawSun || clouds)
	{
		int type = tr.sun_light_enabled ? 1 : 0;
		hSkyShader = g_skyCube.texture.Initialized() ? tr.skyboxCube[type] : tr.skyboxEnv[type];
	}

	const bool seamless = hSkyShader && g_skyCube.texture.Initialized() && GL_Support( R_SEAMLESS_CUBEMAP );
	if( seamless )
		pglEnable( GL_TEXTURE_CUBE_MAP_SEAMLESS );

	for (int i = 0; i < 6; i++)
	{
		if( RI->view.skyMins[0][i] >= RI->view.skyMaxs[0][i] || RI->view.skyMins[1][i] >= RI->view.skyMaxs[1][i] )
			continue;

		GL_DrawSkySide( hSkyShader, i );
	}

	if( seamless )
		pglDisable( GL_TEXTURE_CUBE_MAP_SEAMLESS );
	GL_ClipPlane( true );
	GL_DepthMask( GL_TRUE );
}

void R_DrawSkyPortal(cl_entity_t *skyPortal)
{
	ZoneScoped;

	ref_viewpass_t rvp;
	const float skyFov = skyPortal->curstate.fuser2;
	const float skyScale = skyPortal->curstate.scale;

	GL_DEBUG_SCOPE();
	R_PushRefState();

	rvp.flags = RI->params | RP_SKYPORTALVIEW;
	ClearBits(rvp.flags, RP_CLIPPLANE);
	rvp.viewentity = 0;
	rvp.vieworigin = RI->view.origin;
	rvp.viewangles = RI->view.angles + skyPortal->curstate.angles; // angle offset

	RI->view.frustum.DisablePlane(FRUSTUM_FAR);
	RI->view.frustum.DisablePlane(FRUSTUM_NEAR);
	RI->view.pvspoint = skyPortal->curstate.origin;
	RI->view.port.WriteToArray(rvp.viewport);

	if (skyScale > 0.0f)
	{
		float scale = 1.0f / skyScale;
		rvp.vieworigin = RI->view.origin * scale;
		rvp.vieworigin += skyPortal->curstate.origin;
	}
	else {
		rvp.vieworigin = skyPortal->curstate.origin;
	}
	
	if (skyFov)
	{
		rvp.fov_x = skyFov;
		rvp.fov_y = V_CalcFov(RI->view.fov_x, RI->view.port.GetWidth(), RI->view.port.GetHeight());
	}
	else {
		rvp.fov_x = RI->view.fov_x;
		rvp.fov_y = RI->view.fov_y;
	}

	r_stats.c_sky_passes++;
	R_RenderScene(&rvp, (RefParams)rvp.flags);
	R_PopRefState();
}

void R_CheckSkyPortal(cl_entity_t *skyPortal)
{
	tr.ignore_2d_skybox = false;

	if (tr.sky_camera == NULL)
		return;

	if (!CVAR_TO_BOOL(r_allow_3dsky))
		return;

	if (FBitSet(RI->params, RP_DRAW_OVERVIEW))
		return;

	// don't allow recursive 3d sky
	if (FBitSet(RI->params, RP_SKYPORTALVIEW))
		return;

	if (FBitSet(RI->params, RP_MIRRORVIEW))
		tr.modelorg = RI->view.pvspoint;
	else 
		tr.modelorg = RI->view.origin;

	RI->currententity = GET_ENTITY(0);
	RI->currentmodel = RI->currententity->model;

	if (FBitSet(RI->view.flags, RF_SKYVISIBLE))
	{
		R_DrawSkyPortal(skyPortal);
		tr.ignore_2d_skybox = true;
	}
}
