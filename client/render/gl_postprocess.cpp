//
// written by BUzer for HL: Paranoia modification
//
//		2006

#include "gl_gpu_timer.h"
#include "gl_model_shadows.h"
#include "gl_postprocess.h"
#include "gl_common.h"
#include "const.h"
#include "gl_local.h"
#include "gl_sky_clouds.h"
#include "stringlib.h"
#include "gl_world.h"
#include "gl_cvars.h"
#include "gl_debug.h"
#include "gl_weather_surface.h"
#include "gl_precipitation.h"
#include "render_api/renderer_callbacks.h"

namespace
{
	constexpr float NIGHT_VISION_FADE = 0.3f;	// seconds

	cvar_t *r_nightvision_noise, *r_nightvision_range, *r_nightvision_tube;

	struct NightVision
	{
		bool active = false;
		float amount = 0.0f;
		double last_time = 0.0;
	} g_nightVision;

	// follows the switch, once per frame
	float NightVisionAmount( void )
	{
		const float step = bound( 0.0f, float( tr.time - g_nightVision.last_time ), 1.0f ) / NIGHT_VISION_FADE;
		g_nightVision.last_time = tr.time;
		g_nightVision.amount = bound( 0.0f, g_nightVision.amount + ( g_nightVision.active ? step : -step ), 1.0f );
		return g_nightVision.amount;
	}
}

void R_InitNightVision( void )
{
	r_nightvision_noise = CVAR_REGISTER( "r_nightvision_noise", "1", FCVAR_ARCHIVE );
	r_nightvision_range = CVAR_REGISTER( "r_nightvision_range", "1200", FCVAR_ARCHIVE );
	r_nightvision_tube = CVAR_REGISTER( "r_nightvision_tube", "0", FCVAR_ARCHIVE );
}

void R_SetNightVision( bool active )
{
	g_nightVision.active = active;
}

void R_NightVisionNewMap( void )
{
	g_nightVision = NightVision();
}

static CBasePostEffects	post;
void V_RenderPostEffect(word hProgram, TextureHandle screenMap = TextureHandle::Null());

void CBasePostEffects::InitializeTextures()
{
	InitScreencopyFramebuffer();
	InitTargetColor(0);
	InitDepthOfField();
	InitAutoExposure();

	// Bloom composition must not overwrite any sampled scene mip.
	GL_FreeDrawbuffer(bloom_fbo);
	bloom_fbo = nullptr;
	FREE_TEXTURE(bloom_texture);
	bloom_texture = TextureHandle::Null();
	if (CVAR_TO_BOOL(gl_hdr))
	{
		const int width = Q_max(1, glState.width / 2);
		const int height = Q_max(1, glState.height / 2);
		bloom_texture = CREATE_TEXTURE("*bloom_composite", width, height, NULL,
			TF_COLORBUFFER | TF_HAS_ALPHA | TF_CLAMP | TF_HDR_SCENE_TARGET);
		bloom_fbo = GL_AllocDrawbuffer("*bloom_composite_fbo", width, height, 1);
		GL_AttachColorTextureToFBO(bloom_fbo, bloom_texture, 0);
		GL_CheckFBOStatus(bloom_fbo);
	}
}

void CBasePostEffects::InitializeShaders()
{
	char options[MAX_OPTIONS_LENGTH];
	memset(options, 0, sizeof(options));

	// postprocessing
	postprocessingShader = GL_FindShader("postfx/postprocessing", "postfx/generic", "postfx/postprocessing");

	// gaussian blur for X
	GL_SetShaderDirective(options, "BLUR_X");
	blurShader[0] = GL_FindShader("postfx/gaussblur", "postfx/generic", "postfx/gaussblur", options);

	// gaussian blur for Y
	GL_SetShaderDirective(options, "BLUR_Y");
	blurShader[1] = GL_FindShader("postfx/gaussblur", "postfx/generic", "postfx/gaussblur", options);

	// DOF with bokeh
	dofShader = GL_FindShader("postfx/dofbokeh", "postfx/generic", "postfx/dofbokeh");

	// prepare sunshafts
	genSunShafts = GL_FindShader("postfx/genshafts", "postfx/generic", "postfx/genshafts");

	// render sunshafts
	drawSunShafts = GL_FindShader("postfx/drawshafts", "postfx/generic", "postfx/drawshafts");

	// tonemapping
	if (CVAR_TO_BOOL(r_show_luminance)) {
		GL_SetShaderDirective(options, "DEBUG_LUMINANCE");
	}
	tonemapShader = GL_FindShader("postfx/tonemap", "postfx/generic", "postfx/tonemap", options);

	// automatic exposure correction
	exposureGenShader = GL_FindShader("postfx/generate_exposure", "postfx/generic", "postfx/generate_exposure");
	luminanceGenShader = GL_FindShader("postfx/generate_luminance", "postfx/generic", "postfx/generate_luminance");
	luminanceDownscaleShader = GL_FindShader("postfx/downscale_luminance", "postfx/generic", "postfx/downscale_luminance");

	// bloom effect
	blurMipShader = GL_FindShader("postfx/gaussblurmip", "postfx/generic", "postfx/gaussblurmip");
	bloomShader = GL_FindShader("postfx/bloom", "postfx/generic", "postfx/bloom");

	// rain on the camera
	GL_SetShaderDirective(options, "LENS_DROPS");
	lensShader = GL_FindShader("postfx/postprocessing", "postfx/generic", "postfx/postprocessing", options);

	GL_SetShaderDirective(options, "NIGHT_VISION");
	nightVisionShader = GL_FindShader("postfx/postprocessing", "postfx/generic", "postfx/postprocessing", options);

	// mist in the rain
	mistShader[0] = GL_FindShader("postfx/groundmist", "postfx/groundmist", "postfx/groundmist");
	GL_SetShaderDirective(options, "WEATHER_SKY");
	mistShader[1] = GL_FindShader("postfx/groundmist", "postfx/groundmist", "postfx/groundmist", options);
}

void CBasePostEffects :: InitScreencopyFramebuffer()
{
	int tex_flags = 0;
	bool hdr_rendering = CVAR_TO_BOOL(gl_hdr);

	if (hdr_rendering)
		tex_flags = TF_COLORBUFFER | TF_HAS_ALPHA | TF_HDR_SCENE_TARGET;
	else
		tex_flags = TF_COLORBUFFER;

	FREE_TEXTURE(tr.screen_color);
	FREE_TEXTURE(tr.screen_depth);
	tr.screen_color = CREATE_TEXTURE( "*screencolor", glState.width, glState.height, NULL, tex_flags);
	tr.screen_depth = CREATE_TEXTURE( "*screendepth", glState.width, glState.height, NULL, TF_DEPTHBUFFER ); 
	if (glState.width != glState.screenWidth || glState.height != glState.screenHeight)
	{
		// the last post effect enlarges this image
		GL_Bind(GL_TEXTURE0, tr.screen_color);
		pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	}

	GL_FreeDrawbuffer(tr.screencopy_fbo);
	tr.screencopy_fbo = nullptr;

	if (hdr_rendering)
	{
		tr.screencopy_fbo = GL_AllocDrawbuffer("*screencopy_fbo", glState.width, glState.height, 1);
		GL_AttachColorTextureToFBO(tr.screencopy_fbo, tr.screen_color, 0);
		GL_AttachDepthTextureToFBO(tr.screencopy_fbo, tr.screen_depth, 0);
		GL_CheckFBOStatus(tr.screencopy_fbo);
	}
}

void CBasePostEffects :: InitTargetColor( int slot )
{
	int tex_flags = 0;
	bool hdr_rendering = CVAR_TO_BOOL(gl_hdr);

	if( target_rgb[slot].Initialized() )
	{
		FREE_TEXTURE( target_rgb[slot] );
		target_rgb[slot] = TextureHandle::Null();
	}

	if (hdr_rendering)
		tex_flags = TF_IMAGE | TF_HDR_SCENE_TARGET;
	else
		tex_flags = TF_IMAGE;

	target_rgb[slot] = CREATE_TEXTURE(va( "*target%i", slot ), TARGET_SIZE, TARGET_SIZE, NULL, tex_flags);
}

void CBasePostEffects :: RequestScreenColor( void )
{
	bool hdr_rendering = CVAR_TO_BOOL(gl_hdr);
	GL_Bind(GL_TEXTURE0, tr.screen_color);
	if (m_bSceneInCopy)
	{
		// already there, the caller draws the next image into the framebuffer
		m_bSceneInCopy = false;
		return;
	}

	if (hdr_rendering)
	{
		pglBindFramebuffer(GL_DRAW_FRAMEBUFFER, tr.screencopy_fbo->id);
		pglBlitFramebuffer(0, 0, glState.width, glState.height, 0, 0, glState.width, glState.height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
		pglBindFramebuffer(GL_FRAMEBUFFER_EXT, glState.frameBuffer);
	}
	else
	{
		pglCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, glState.width, glState.height);
	}
}

void CBasePostEffects :: RequestScreenDepth( void )
{
	bool hdr_rendering = CVAR_TO_BOOL(gl_hdr);
	GL_Bind(GL_TEXTURE0, tr.screen_depth);
	if (hdr_rendering)
	{
		pglBindFramebuffer(GL_DRAW_FRAMEBUFFER, tr.screencopy_fbo->id);
		pglBlitFramebuffer(0, 0, glState.width, glState.height, 0, 0, glState.width, glState.height, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
		pglBindFramebuffer(GL_FRAMEBUFFER_EXT, glState.frameBuffer);
	}
	else
	{
		pglCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, glState.width, glState.height);
	}
}

void CBasePostEffects :: RequestTargetCopy( int slot )
{
	GL_Bind(GL_TEXTURE0, target_rgb[slot]);
	pglCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, TARGET_SIZE, TARGET_SIZE);
}

void CBasePostEffects::PrintLuminanceValue()
{
	if (!CVAR_TO_BOOL(r_show_luminance))
		return;

	float luminance;
	char valueString[32];
	int	width = avg_luminance_texture.GetWidth();
	int	height = avg_luminance_texture.GetHeight();
	pglBindFramebuffer(GL_READ_FRAMEBUFFER, avg_luminance_fbo[0]->id);
	pglReadPixels(width / 2, height / 2, 1, 1, GL_GREEN, GL_FLOAT, &luminance);
	pglBindFramebuffer(GL_FRAMEBUFFER_EXT, glState.frameBuffer);

	Q_snprintf(valueString, sizeof(valueString), "%.2f", luminance);
	gEngfuncs.pfnCenterPrint(valueString);
}

void CBasePostEffects::RenderAverageLuminance()
{
	GL_DEBUG_SCOPE();

	// render luminance to first mip
	gl_drawbuffer_t *baseLevel = avg_luminance_fbo[0];
	pglViewport(0, 0, baseLevel->width, baseLevel->height);
	pglBindFramebuffer(GL_DRAW_FRAMEBUFFER, baseLevel->id);
	V_RenderPostEffect(luminanceGenShader, tr.screen_hdr_fbo->colortarget[0]);

	// downscale luminance to other mips
	GL_BindShader(&glsl_programs[luminanceDownscaleShader]);
	const int mipCount = GL_TextureMipCount(baseLevel->width, baseLevel->height);
	for (int a = 2, i = 1; i < mipCount; ++i, a *= 2)
	{
		gl_drawbuffer_t *fbo = avg_luminance_fbo[i];
		int w = Q_max(fbo->width / a, 1);
		int h = Q_max(fbo->height / a, 1);
		
		for (int j = 0; j < RI->currentshader->numUniforms; j++)
		{
			uniform_t *u = &RI->currentshader->uniforms[j];
			switch (u->type)
			{
				case UT_SCREENMAP:
					u->SetValue(avg_luminance_texture.ToInt());
					break;
				case UT_SCREENSIZEINV:
					u->SetValue(1.0f / (float)w, 1.0f / (float)h);
					break;
				case UT_MIPLOD:
					u->SetValue((float)(i - 1));
					break;
				case UT_TEXCOORDCLAMP:
					u->SetValue(0.0f, 0.0f, 1.0f, 1.0f);
					break;
			}
		}

		pglViewport(0, 0, w, h);
		GL_Bind(GL_TEXTURE0, avg_luminance_texture);
		// The attached destination mip must not be accessible to sampling.
		pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, i - 1);
		pglBindFramebuffer(GL_FRAMEBUFFER_EXT, fbo->id);
		RenderFSQ(glState.width, glState.height);
	}

	// restore GL state
	GL_Bind(GL_TEXTURE0, avg_luminance_texture);
	pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, mipCount - 1);
	GL_CleanupAllTextureUnits();
	pglViewport(0, 0, glState.width, glState.height);
	pglBindFramebuffer(GL_FRAMEBUFFER_EXT, glState.frameBuffer);
}

TextureHandle CBasePostEffects::RenderExposureStorage()
{
	static int fboIndex = 0;
	const int sourceIndex = fboIndex % 2;
	const int destIndex = (fboIndex + 1) % 2;
	gl_drawbuffer_t *fbo = avg_luminance_fbo[0];
	const float mipCount = static_cast<float>(GL_TextureMipCount(fbo->width, fbo->height));

	GL_DEBUG_SCOPE();
	GL_BindShader(&glsl_programs[exposureGenShader]);
	fboIndex = (fboIndex + 1) % 2;

	for (int j = 0; j < RI->currentshader->numUniforms; j++)
	{
		uniform_t *u = &RI->currentshader->uniforms[j];
		switch (u->type)
		{
			case UT_SCREENMAP:
				u->SetValue(avg_luminance_texture.ToInt());
				break;
			case UT_NORMALMAP:
				u->SetValue(exposure_storage_texture[sourceIndex].ToInt());
				break;
			case UT_MIPLOD:
				u->SetValue(mipCount - 1);
				break;
			case UT_TIMEDELTA: 
				u->SetValue((float)tr.frametime);
				break;
		}
	}

	pglViewport(0, 0, 1, 1);
	pglBindFramebuffer(GL_FRAMEBUFFER_EXT, exposure_storage_fbo[destIndex]->id);
	RenderFSQ(glState.width, glState.height);

	// restore GL state
	pglViewport(0, 0, glState.width, glState.height);
	pglBindFramebuffer(GL_FRAMEBUFFER_EXT, glState.frameBuffer);
	GL_CleanupAllTextureUnits();
	return exposure_storage_texture[destIndex];
}

void CBasePostEffects :: SetNormalViewport( void )
{
	RI->glstate.viewport.SetAsCurrent();
}

void CBasePostEffects :: SetTargetViewport( void )
{
	pglViewport( 0, 0, TARGET_SIZE, TARGET_SIZE );
}

void CBasePostEffects :: InitDepthOfField( void )
{

}
 
void CBasePostEffects::InitAutoExposure()
{
	// Half of the scene is enough: the generator averages four log luminance
	// samples per pixel, so no scene pixel is lost up to twice this size.
	const int texWidth = Q_max(1, Q_min(1280, glState.width) / 2);
	const int texHeight = Q_max(1, Q_min(720, glState.height) / 2);
	const int mipCount = GL_TextureMipCount(texWidth, texHeight);
	// Exposure zero is an unset-history sentinel; the first metered frame
	// initializes it from scene luminance in generate_exposure_fp.glsl.
	const vec3_t colorBlack = vec3_t(0.0f, 0.0f, 0.0f);

	if (avg_luminance_fbo)
	{
		for (int i = 0; i < avg_luminance_mip_count; ++i) {
			GL_FreeDrawbuffer(avg_luminance_fbo[i]);
		}
		delete[] avg_luminance_fbo;
		avg_luminance_fbo = nullptr;
	}

	// R stores log2 luminance for metering; G retains raw luminance for the
	// pixel readback. Both must survive the full HDR scene range.
	FREE_TEXTURE(avg_luminance_texture);
	avg_luminance_texture = CREATE_TEXTURE("*screen_avg_luminance", texWidth, texHeight, NULL, TF_HDR_RENDER_TARGET);
	GL_Bind(GL_TEXTURE0, avg_luminance_texture);
	pglGenerateMipmap(GL_TEXTURE_2D);
	pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	GL_Bind(GL_TEXTURE0, TextureHandle::Null());

	avg_luminance_fbo = new gl_drawbuffer_t*[mipCount];
	avg_luminance_mip_count = mipCount;
	for (int i = 0; i < mipCount; ++i)
	{
		avg_luminance_fbo[i] = GL_AllocDrawbuffer("*screen_avg_luminance_fbo", texWidth, texHeight, 1);
		GL_AttachColorTextureToFBO(avg_luminance_fbo[i], avg_luminance_texture, 0, 0, i);
		GL_CheckFBOStatus(avg_luminance_fbo[i]);
	}

	for (int i = 0; i < 2; ++i) 
	{
		FREE_TEXTURE(exposure_storage_texture[i]);
		GL_FreeDrawbuffer(exposure_storage_fbo[i]);
		exposure_storage_texture[i] = CREATE_TEXTURE(va("*exposure_storage%d", i), 1, 1, NULL, TF_HDR_RENDER_TARGET);

		GL_Bind(GL_TEXTURE0, exposure_storage_texture[i]);
		pglTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 1, 1, GL_RGB, GL_FLOAT, &colorBlack.x);
		GL_Bind(GL_TEXTURE0, TextureHandle::Null());

		exposure_storage_fbo[i] = GL_AllocDrawbuffer("*exposure_storage_fbo", 1, 1, 1);
		GL_AttachColorTextureToFBO(exposure_storage_fbo[i], exposure_storage_texture[i], 0);
		GL_CheckFBOStatus(exposure_storage_fbo[i]);
	}
}

bool CBasePostEffects :: ProcessDepthOfField( void )
{
	if( !CVAR_TO_BOOL( r_dof ) ) // or no iron sight on weapon
		return false; // disabled or unitialized

	if( m_flDOFStartTime == 0.0f )
		return false; // iron sight disabled

	if( !Begin( )) 
		return false;

	if( m_flDOFStartTime != 0.0f )
	{
		float flDegree = (tr.time - m_flDOFStartTime) / 0.3f;

		if( flDegree >= 1.0f )
		{
			// all done. holds the final value
			m_flLastLength = m_flStartLength + m_flOffsetLength;
			m_flDOFStartTime = 0.0f; // done
		}
		else
		{
			// evaluate focal length
			m_flLastLength = m_flStartLength + m_flOffsetLength * flDegree;
		}
	}

	float zNear = Z_NEAR; // fixed
	float zFar = RI->view.farClip;
	float depthValue = 0.0f;

	// get current depth value
	// TODO refactor it to get rid of glReadPixels, because it's slow as fuck
	// 1. do trace from camera to point along view direction
	// 2. convert collision point coordinates to view space
	// 3. compute depth value using formula (z - near) / (far - near) (in this case we don't need linearization)
	pglReadPixels( glState.width >> 1, glState.height >> 1, 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &depthValue );
	depthValue = -zFar * zNear / ( depthValue * ( zFar - zNear ) - zFar ); // linearize it
	float holdTime = bound( 0.01f, r_dof_hold_time->value, 0.5f );
	float changeTime = bound( 0.1f, r_dof_change_time->value, 2.0f );

	if( Q_round( m_flCachedDepth, 10 ) != Q_round( depthValue, 10 ))
	{
		m_flStartTime = 0.0f; // cancelling changes
		m_flDelayTime = tr.time; // make sure what focal point is not changed more than 0.5 secs
		m_flStartDepth = m_flLastDepth; // get last valid depth
		m_flOffsetDepth = depthValue - m_flStartDepth;
		m_flCachedDepth = depthValue;
	}

	if(( tr.time - m_flDelayTime ) > holdTime && m_flStartTime == 0.0f && m_flDelayTime != 0.0f )
	{
		// begin the change depth
		m_flStartTime = tr.time;
	}

	if( m_flStartTime != 0.0f )
	{
		float flDegree = (tr.time - m_flStartTime) / changeTime;

		if( flDegree >= 1.0f )
		{
			// all done. holds the final value
			m_flLastDepth = m_flStartDepth + m_flOffsetDepth;
			m_flStartTime = m_flDelayTime = 0.0f;
		}
		else
		{
			// evaluate focal depth
			m_flLastDepth = m_flStartDepth + m_flOffsetDepth * flDegree;
		}
	}

	return true;
}

bool CBasePostEffects :: ProcessSunShafts( void )
{
	if( !CVAR_TO_BOOL( v_sunshafts ))
		return false;

	if( !FBitSet( world->features, WORLD_HAS_SKYBOX ))
		return false;

	if( tr.sky_normal == g_vecZero || tr.worldSkySun * R_SkyCloudsSunFactor() <= 0.0f )
		return false;

	// update blur params
	blurFactor[0] = 0.15f;
	blurFactor[1] = 0.15f;

	if( tr.sun_light_enabled ) m_vecSunLightColor = tr.sun_diffuse;
	else m_vecSunLightColor = tr.sky_ambient * (1.0f/128.0f) * tr.diffuseFactor;
	Vector sunPos = tr.cached_vieworigin + tr.sky_normal * 1000.0;
	ColorNormalize( m_vecSunLightColor, m_vecSunLightColor );
	m_vecSunLightColor = m_vecSunLightColor * tr.worldSkySun * R_SkyCloudsSunFactor();

	Vector ndc, view;

	// project sunpos to screen 
	R_TransformWorldToDevice( sunPos, ndc );
	R_TransformDeviceToScreen( ndc, m_vecSunPosition );
	m_vecSunPosition.z = DotProduct( -tr.sky_normal, GetVForward( ));

	if( m_vecSunPosition.z < 0.01f )
		return false; // fade out

	// convert to screen pixels
	m_vecSunPosition.x = m_vecSunPosition.x / glState.width;
	m_vecSunPosition.y = m_vecSunPosition.y / glState.height;

	return Begin();
}

bool CBasePostEffects :: Begin( void )
{
	// we are in cubemap rendering mode
	if( !RP_NORMALPASS( ))
		return false;

	if( !CVAR_TO_BOOL( v_posteffects ))
		return false;

	GL_Setup2D();

	return true;
}

void CBasePostEffects :: End( void )
{
	GL_CleanUpTextureUnits( 0 );
	GL_BindShader( NULL );
	GL_Setup3D();
}

void InitPostEffects()
{
	v_posteffects = CVAR_REGISTER( "gl_posteffects", "1", FCVAR_ARCHIVE );
	v_sunshafts = CVAR_REGISTER( "gl_sunshafts", "1", FCVAR_ARCHIVE );
	r_postfx_enable = CVAR_REGISTER("r_postfx_enable", "1.0", 0);
	r_tonemap = CVAR_REGISTER("r_tonemap", "1", FCVAR_ARCHIVE);
	r_bloom = CVAR_REGISTER("r_bloom", "1", FCVAR_ARCHIVE);
	r_bloom_scale = CVAR_REGISTER("r_bloom_scale", "0.7", FCVAR_ARCHIVE);
	memset( &post, 0, sizeof( post ));
	post.InitializeShaders();
	R_InitModelShadows();
}

void InitPostTextures()
{
	post.InitializeTextures();
	GL_BindDrawbuffer(NULL); // the status checks leave their target bound, without HDR nobody else rebinds it
}

void InitPostprocessShaders()
{
	post.InitializeShaders();
	R_InitModelShadows();
}

// rectangle version
void RenderFSQ( void )
{
	float screenWidth = (float)glState.width;
	float screenHeight = (float)glState.height;

	pglBegin( GL_QUADS );
		pglTexCoord2f( 0.0f, screenHeight );
		pglVertex2f( 0.0f, 0.0f );
		pglTexCoord2f( screenWidth, screenHeight );
		pglVertex2f( screenWidth, 0.0f );
		pglTexCoord2f( screenWidth, 0.0f );
		pglVertex2f( screenWidth, screenHeight );
		pglTexCoord2f( 0.0f, 0.0f );
		pglVertex2f( 0.0f, screenHeight );
	pglEnd();
}

void RenderFSQ( int wide, int tall )
{
	float screenWidth = (float)wide;
	float screenHeight = (float)tall;

	pglBegin( GL_QUADS );
		pglTexCoord2f( 0.0f, 1.0f );
		pglNormal3fv( tr.screen_normals[0] );
		pglVertex2f( 0.0f, 0.0f );
		pglTexCoord2f( 1.0f, 1.0f );
		pglNormal3fv( tr.screen_normals[1] );
		pglVertex2f( screenWidth, 0.0f );
		pglTexCoord2f( 1.0f, 0.0f );
		pglNormal3fv( tr.screen_normals[2] );
		pglVertex2f( screenWidth, screenHeight );
		pglTexCoord2f( 0.0f, 0.0f );
		pglNormal3fv( tr.screen_normals[3] );
		pglVertex2f( 0.0f, screenHeight );
	pglEnd();
}

void GL_DrawScreenSpaceQuad( void )
{
	pglBegin( GL_QUADS );
		pglTexCoord2f( 0.0f, 1.0f );
		pglNormal3fv( tr.screen_normals[0] );
		pglVertex3f( 0.0f, 0.0f, 0.0f );
		pglNormal3fv( tr.screen_normals[1] );
		pglTexCoord2f( 0.0f, 0.0f );
		pglVertex3f( 0.0f, glState.height, 0.0f );
		pglNormal3fv( tr.screen_normals[2] );
		pglTexCoord2f( 1.0f, 0.0f );
		pglVertex3f( glState.width, glState.height, 0.0f );
		pglNormal3fv( tr.screen_normals[3] );
		pglTexCoord2f( 1.0f, 1.0f );
		pglVertex3f( glState.width, 0.0f, 0.0f );
	pglEnd();
}

void V_RenderPostEffect( word hProgram, TextureHandle screenMap )
{
	if( hProgram <= 0 )
	{
		GL_BindShader( NULL );
		return; // bad shader?
	}

	if( RI->currentshader != &glsl_programs[hProgram] )
	{
		// force to bind new shader
		GL_BindShader( &glsl_programs[hProgram] );
	}

	glsl_program_t *shader = RI->currentshader;

	// setup specified uniforms (and texture bindings)
	for( int i = 0; i < shader->numUniforms; i++ )
	{
		uniform_t *u = &shader->uniforms[i];

		switch( u->type )
		{
		case UT_SCREENMAP:
			if( screenMap.Initialized() )
				u->SetValue( screenMap.ToInt() );
			else if( post.m_bUseTarget ) // HACKHACK
				u->SetValue( post.target_rgb[0].ToInt() );
			else u->SetValue( tr.screen_color.ToInt() );
			break;
		case UT_DEPTHMAP:
			u->SetValue( tr.screen_depth.ToInt() );
			break;
		case UT_COLORMAP:
			u->SetValue( post.target_rgb[0].ToInt() );
			break;
		case UT_BRIGHTNESS:
			u->SetValue(post.fxParameters.GetBrightness());
			break;
		case UT_SATURATION:
			u->SetValue(post.fxParameters.GetSaturation());
			break;
		case UT_CONTRAST:
			u->SetValue(post.fxParameters.GetContrast());
			break;
		case UT_COLORLEVELS:
			u->SetValue(post.fxParameters.GetRedLevel(), post.fxParameters.GetGreenLevel(), post.fxParameters.GetBlueLevel());
			break;
		case UT_VIGNETTESCALE:
			u->SetValue(post.fxParameters.GetVignetteScale());
			break;
		case UT_FILMGRAINSCALE:
			u->SetValue(post.fxParameters.GetFilmGrainScale());
			break;
		case UT_ACCENTCOLOR:
		{
			const Vector &accentColor = post.fxParameters.GetAccentColor();
			u->SetValue(accentColor.x, accentColor.y, accentColor.z, post.fxParameters.GetColorAccentScale());
			break;
		}
		case UT_BLURFACTOR:
			u->SetValue( post.blurFactor[0], post.blurFactor[1] );
			break;
		case UT_SCREENSIZEINV:
			u->SetValue( 1.0f / (float)glState.width, 1.0f / (float)glState.height );
			break;
		case UT_SCREENWIDTH:
			u->SetValue( (float)glState.width );
			break;
		case UT_SCREENHEIGHT:
			u->SetValue( (float)glState.height );
			break;
		case UT_FOCALDEPTH:
			u->SetValue( post.m_flLastDepth );
			break;
		case UT_FOCALLENGTH:
			u->SetValue( post.m_flLastLength );
			break;
		case UT_DOFDEBUG:
			u->SetValue( CVAR_TO_BOOL( r_dof_debug ));
			break;
		case UT_FSTOP:
			u->SetValue( r_dof_fstop->value );
			break;
		case UT_ZFAR:
			u->SetValue( RI->view.farClip );
			break;
		case UT_LIGHTGAMMA:
			u->SetValue( tr.light_gamma );
			break;
		case UT_AMBIENTFACTOR:
			u->SetValue( tr.ambientFactor );
			break;
		case UT_SUNREFRACT:
			u->SetValue( tr.sun_refract );
			break;
		case UT_REALTIME:
			u->SetValue( (float)tr.time );
			break;
		case UT_LIGHTDIFFUSE:
			u->SetValue( post.m_vecSunLightColor.x, post.m_vecSunLightColor.y, post.m_vecSunLightColor.z );
			break;
		case UT_LIGHTORIGIN:
			u->SetValue( post.m_vecSunPosition.x, post.m_vecSunPosition.y, post.m_vecSunPosition.z ); 
			break;
		case UT_FOGPARAMS:
			u->SetValue( tr.fogColor[0], tr.fogColor[1], tr.fogColor[2], tr.fogDensity );
			break;
		case UT_FOGRANGE:
			u->SetValue( tr.fogStart, tr.fogHeight );
			break;
		case UT_VIEWORIGIN:
			u->SetValue( GetVieworg().x, GetVieworg().y, GetVieworg().z );
			break;
		case UT_WEATHERMAP:
			u->SetValue( R_WeatherMap().ToInt() );
			break;
		case UT_WEATHERSKY:
			u->SetValue( R_SkyCube().ToInt() );
			break;
		case UT_WEATHERPARAMS:
		{
			const float *weather = R_WeatherSurfaceParams();
			u->SetValue( weather[0], weather[1], weather[2], weather[3] );
			break;
		}
		case UT_LENSPARAMS:
		{
			const float *lens = R_LensDropParams();
			u->SetValue( lens[0], lens[1], lens[2], lens[3] );
			break;
		}
		case UT_NIGHTVISION:
			u->SetValue( g_nightVision.amount, bound( 0.0f, r_nightvision_noise->value, 2.0f ),
				Q_max( r_nightvision_range->value, 0.0f ), bound( 0.0f, r_nightvision_tube->value, 2.0f ));
			break;
		case UT_MISTPARAMS:
		{
			const float *mist = R_GroundMistParams();
			u->SetValue( mist[0], mist[1], mist[2], mist[3] );
			break;
		}
		default:
			ALERT( at_error, "%s: unhandled uniform %s\n", RI->currentshader->name, u->name );
			break;
		}
	}

	// render a fullscreen quad
	RenderFSQ( glState.width, glState.height );
}

void RenderBlur( float blurX, float blurY )
{
	if( !blurX && !blurY )
		return;

	// update blur params
	post.blurFactor[0] = blurX;
	post.blurFactor[1] = blurY;

	if( !post.Begin( )) return;

	// do vertical blur
	post.RequestScreenColor();
	V_RenderPostEffect( post.blurShader[0] );

	// do horizontal blur
	post.RequestScreenColor();
	V_RenderPostEffect( post.blurShader[1] );

	post.End();
}

void RenderPostprocessing()
{
	CGpuTimerScope gpuTimer( "postfx" );
	// we are in cubemap rendering mode
	if (!RP_NORMALPASS())
		return;

	GL_DEBUG_SCOPE();
	if (R_GetPostFxEnabled()) {
		Renderer_GetClientAPI().GetPostFxState( &post.fxParameters );
	}
	else
	{
		// use default values
		post.fxParameters = CPostFxParameters::Defaults();
	}

	GL_Setup2D();
	post.RequestScreenColor();
	const float amplifier = NightVisionAmount();
	if( amplifier > 0.0f )
		post.RequestScreenDepth();	// for its range
	if (CVAR_TO_BOOL(gl_hdr))
	{
		// last effect of the frame, its output has the format of the screen
		GL_ResolveHdrDepth();
		GL_BindFBO(FBO_MAIN);
		pglViewport(0, 0, glState.screenWidth, glState.screenHeight);
	}
	const bool drops = R_LensDropParams()[0] > 0.0f && post.lensShader > 0 && !R_ViewInLiquid();
	word shader = drops ? post.lensShader : post.postprocessingShader;
	if( amplifier > 0.0f && post.nightVisionShader > 0 )
		shader = post.nightVisionShader;
	V_RenderPostEffect( shader );
	post.End();
}

/*
================
R_GetPostFxEnabled

post effects state for the client code
================
*/
bool R_GetPostFxEnabled( void )
{
	return CVAR_TO_BOOL( r_postfx_enable );
}

void R_SetPostFxEnabled( bool enabled )
{
	r_postfx_enable->value = enabled ? 1.0f : 0.0f;
}

void RenderUnderwaterBlur( void )
{
	if( !CVAR_TO_BOOL( cv_water ) || tr.waterlevel < 3 )
		return;

	float factor = sin( tr.time * 0.1f * ( M_PI * 2.7f ));
	float blurX = RemapVal( factor, -1.0f, 1.0f, 0.18f, 0.23f );
	float blurY = RemapVal( factor, -1.0f, 1.0f, 0.15f, 0.24f );

	GL_DEBUG_SCOPE();
	RenderBlur( blurX, blurY );
}

void RenderNerveGasBlur( void )
{
	float blurAmount = 0.0f; // FIXME STUB gHUD.m_flBlurAmount
	if (blurAmount <= 0.0f )
		return;

	float factor = sin( tr.time * 0.4f * ( M_PI * 1.7f ));
	float blurX = RemapVal( factor, -1.0f, 1.0f, 0.0f, 0.3f );
	float blurY = RemapVal( factor, -1.0f, 1.0f, 0.0f, 0.3f );

	blurX = bound( 0.0f, blurX, blurAmount);
	blurY = bound( 0.0f, blurY, blurAmount);

	GL_DEBUG_SCOPE();
	RenderBlur( blurX, blurY );
}

void RenderDOF( void )
{
	CGpuTimerScope gpuTimer( "dof" );
	if( !post.ProcessDepthOfField( ))
		return;

	GL_DEBUG_SCOPE();
	post.RequestScreenColor();
	post.RequestScreenDepth();
	V_RenderPostEffect( post.dofShader );
	post.End();
}

// drawn on the opaque scene and on water, before the drops
void RenderGroundMist( void )
{
	if( R_GroundMistParams()[0] <= 0.0f || R_ViewInLiquid() || !RP_NORMALPASS( ))
		return;

	CGpuTimerScope gpuTimer( "mist" );
	GL_DEBUG_SCOPE();
	post.RequestScreenDepth();
	GL_Setup2D();

	// corners in the order of RenderFSQ
	const Vector right = GetVRight() * tan( DEG2RAD( RI->view.fov_x * 0.5f ));
	const Vector up = GetVUp() * tan( DEG2RAD( RI->view.fov_y * 0.5f ));
	tr.screen_normals[0] = GetVForward() - right + up;
	tr.screen_normals[1] = GetVForward() + right + up;
	tr.screen_normals[2] = GetVForward() + right - up;
	tr.screen_normals[3] = GetVForward() - right - up;

	GL_Blend( GL_TRUE );
	pglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
	V_RenderPostEffect( post.mistShader[R_SkyCube().Initialized() ? 1 : 0] );
	GL_Blend( GL_FALSE );
	post.End();
}

void RenderSunShafts( void )
{
	CGpuTimerScope gpuTimer( "sunshafts" );
	if( !post.ProcessSunShafts( ))
		return;

	GL_DEBUG_SCOPE();
	post.RequestScreenColor();
	post.RequestScreenDepth();

	// we operate in small window to increase speedup
	post.SetTargetViewport();
	V_RenderPostEffect( post.genSunShafts );
	post.RequestTargetCopy( 0 );

	post.m_bUseTarget = true;
	V_RenderPostEffect( post.blurShader[0] );
	post.RequestTargetCopy( 0 );
	V_RenderPostEffect( post.blurShader[1] );
	post.RequestTargetCopy( 0 );
	post.m_bUseTarget = false;

	// back to normal size
	post.SetNormalViewport();
	V_RenderPostEffect( post.drawSunShafts );
	post.End();
}

// Returns true if post.bloom_texture has to be added by the tonemapping.
bool RenderBloom()
{
	CGpuTimerScope gpuTimer( "bloom" );
	if (!CVAR_TO_BOOL(r_bloom) || CVAR_TO_BOOL(r_show_luminance)) 
		return false;

	if (FBitSet(RI->params, RP_ENVVIEW)) // no bloom in cubemaps
		return false;

	if (post.blurMipShader <= 0)
	{
		GL_BindShader(NULL);
		return false; // bad shader?
	}

	if (post.bloomShader <= 0)
	{
		GL_BindShader(NULL);
		return false; // bad shader?
	}

	GL_DEBUG_SCOPE();
	GL_BindShader(&glsl_programs[post.blurMipShader]);
	GL_Bind(GL_TEXTURE0, tr.screen_hdr_fbo->colortarget[0]);
	GL_Setup2D();

	int w = glState.width;
	int h = glState.height;
	glsl_program_t *shader = RI->currentshader;
	// bloom_fp.glsl reads the levels up to 6
	const int allMips = tr.screen_hdr_fbo_mip_count + 1;
	const int mipCount = Q_min(allMips, 7);
	if (mipCount < 2)
	{
		post.End();
		return false;
	}

	// render and blur mips
	for (int i = 0; i < (mipCount - 1); i++)
	{
		w = Q_max(1, w / 2);
		h = Q_max(1, h / 2);

		pglViewport(0, 0, w, h);
		for (int j = 0; j < shader->numUniforms; j++)
		{
			uniform_t *u = &shader->uniforms[j];
			switch (u->type)
			{
				case UT_SCREENSIZEINV:
					u->SetValue(1.0f / (float)w, 1.0f / (float)h);
					break;
				case UT_MIPLOD:
					u->SetValue((float)i);
					break;
				case UT_TEXCOORDCLAMP:
					u->SetValue(0.0f, 0.0f, 1.0f, 1.0f);
					break;
				case UT_BLOOMFIRSTPASS:
					u->SetValue((i < 1) ? 1 : 0);
					break;
				case UT_REFRACTSCALE:
					u->SetValue(r_bloom_scale->value);
					break;
			}
		}

		pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, i);
		pglBindFramebuffer(GL_FRAMEBUFFER_EXT, tr.screen_hdr_fbo_mip[i]);
		RenderFSQ(glState.width, glState.height);
	}

	pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, mipCount - 1);
	w = Q_max(1, glState.width / 2);
	h = Q_max(1, glState.height / 2);

	// Composite into a different texture, never into a mip we are sampling.
	pglViewport(0, 0, w, h);
	pglBindFramebuffer(GL_FRAMEBUFFER_EXT, post.bloom_fbo->id);
	GL_BindShader(&glsl_programs[post.bloomShader]);

	shader = RI->currentshader;
	for (int j = 0; j < shader->numUniforms; j++)
	{
		uniform_t *u = &shader->uniforms[j];
		switch (u->type)
		{
			case UT_MIPLOD:
				u->SetValue((float)(mipCount - 1));
				break;
		}
	}
	RenderFSQ(glState.width, glState.height);

	GL_Bind(GL_TEXTURE0, tr.screen_hdr_fbo->colortarget[0]);
	pglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, allMips - 1);
	pglViewport(0, 0, glState.width, glState.height);
	pglBindFramebuffer(GL_FRAMEBUFFER_EXT, glState.frameBuffer);
	if (CVAR_TO_BOOL(r_tonemap) && post.tonemapShader > 0)
	{
		post.End();
		return true;
	}

	// Add the independent composite to the scene base level.
	GL_BindShader(NULL);
	GL_Bind(GL_TEXTURE0, post.bloom_texture);
	GL_Blend(GL_TRUE);
	pglBlendFunc(GL_ONE, GL_ONE);
	RenderFSQ(glState.width, glState.height);
	GL_Blend(GL_FALSE);
	post.End();
	return false;
}

void RenderTonemap(bool addBloom)
{
	CGpuTimerScope gpuTimer( "tonemap" );
	if (!CVAR_TO_BOOL(r_tonemap) || post.tonemapShader <= 0)
		return;

	GL_DEBUG_SCOPE();
	GL_Setup2D();
	TextureHandle exposureTexture = post.RenderExposureStorage();

	GL_BindShader(&glsl_programs[post.tonemapShader]);
	glsl_program_t *shader = RI->currentshader;
	for (int i = 0; i < shader->numUniforms; i++)
	{
		uniform_t *u = &shader->uniforms[i];
		switch (u->type)
		{
			case UT_SCREENMAP:
				u->SetValue(tr.screen_hdr_fbo->colortarget[0].ToInt());
				break;
			case UT_COLORMAP:
				u->SetValue(exposureTexture.ToInt());
				break;
			case UT_NORMALMAP:
				u->SetValue(addBloom ? post.bloom_texture.ToInt() : tr.blackTexture.ToInt());
				break;
		}
	}

	// the scene can't be read and written at once, so the result goes into the copy
	pglBindFramebuffer(GL_FRAMEBUFFER_EXT, tr.screencopy_fbo->id);
	RenderFSQ(glState.width, glState.height);
	if (RP_NORMALPASS() && post.postprocessingShader > 0 && r_drawentities->value <= 1.0f) // debug models are drawn into the framebuffer next
	{
		// no copy back: the next effect reads the image from there
		pglBindFramebuffer(GL_FRAMEBUFFER_EXT, glState.frameBuffer);
		post.m_bSceneInCopy = true;
	}
	else
	{
		pglBindFramebuffer(GL_DRAW_FRAMEBUFFER, glState.frameBuffer);
		pglBlitFramebuffer(0, 0, glState.width, glState.height, 0, 0, glState.width, glState.height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
		pglBindFramebuffer(GL_FRAMEBUFFER_EXT, glState.frameBuffer);
	}
	post.PrintLuminanceValue();
	post.End();
}

void RenderAverageLuminance()
{
	CGpuTimerScope gpuTimer( "luminance" );
	ZoneScoped;
	if (!CVAR_TO_BOOL(r_tonemap)) // the only user of the measured luminance
		return;

	GL_DEBUG_SCOPE();
	GL_Setup2D();
	post.RenderAverageLuminance();
	post.End();
}
