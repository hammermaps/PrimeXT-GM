/*
postprocessing_fp.glsl - generic postprocessing shader
Copyright (C) 2014 Uncle Mike
Copyright (C) 2022 SNMetamorph

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/

#include "const.h"
#include "mathlib.h"
#if defined( LENS_DROPS )
#include "lens_drops.h"
#endif

uniform sampler2D	u_ScreenMap;
uniform float		u_RealTime;
uniform float		u_Brightness;
uniform float		u_Saturation;
uniform float		u_Contrast;
uniform vec3 		u_ColorLevels;
uniform vec4		u_AccentColor;
uniform float		u_VignetteScale;
uniform float		u_FilmGrainScale;
#if defined( NIGHT_VISION )
uniform float		u_NightVision;	// 0 to 1 while the goggles switch
#endif

varying vec2		var_TexCoord;

vec3 AdjustBrightness(vec3 color)
{
	return color + u_Brightness;
}

vec3 AdjustSaturation(vec3 color)
{
	float luminance = GetLuminance(color);
	return mix(vec3(luminance), color, u_Saturation);
}

vec3 AdjustContrast(vec3 color)
{
	return 0.5 + u_Contrast * (color - 0.5);
}

vec3 AdjustColorLevels(vec3 color)
{
	return color * u_ColorLevels;
}

vec3 ApplyVignette(vec3 color)
{
	const float intensity = 19.0;
	const float curvature = 0.25;
	vec2 uv = var_TexCoord * (1.0 - var_TexCoord.yx);
	float vig = uv.x * uv.y * intensity;
	return color * mix(1.0, clamp(pow(vig, curvature), 0.0, 1.0), u_VignetteScale);
}

vec3 ApplyFilmGrain(vec3 color)
{
	float noise = fract(sin(dot(var_TexCoord, vec2(12.9898, 78.233) * u_RealTime)) * 43758.5453);
	return mix(color, vec3(0.5), noise * u_FilmGrainScale);
}

vec3 ApplyColorAccent(vec3 color)
{
	const float threshold = 0.999;
	float scale = u_AccentColor.a;
	vec3 monochrome = vec3(GetLuminance(color));
	vec3 probeColor = normalize(color + vec3(0.001)); // to avoid normalizing null vector
	vec3 desiredColor = normalize(u_AccentColor.rgb + vec3(0.001));
	float t = dot(probeColor, desiredColor);
	float f = smoothstep(threshold - 0.1, threshold, t);
	vec3 b = mix(color, monochrome, scale);
	return mix(b, color, f);
}

#if defined( NIGHT_VISION )
// light amplifier: dark places gain the most, bright ones burn out
vec3 ApplyNightVision(vec3 color)
{
	float light = GetLuminance(color);
	float gained = 1.0 - exp(-light * 7.0);
	float noise = fract(sin(dot(gl_FragCoord.xy + fract(u_RealTime) * 71.0, vec2(12.9898, 78.233))) * 43758.5453);
	gained += (noise - 0.5) * 0.09 * (1.0 - gained);
	gained *= mod(floor(gl_FragCoord.y * 0.5), 2.0) * 0.12 + 0.88;	// lines of the tube
	float edge = 1.0 - smoothstep(0.35, 0.75, length(var_TexCoord - 0.5));
	vec3 tube = max(gained, 0.0) * vec3(0.18, 1.0, 0.22) + vec3(0.0, 0.004, 0.0);
	return mix(color, tube * mix(0.15, 1.0, edge), u_NightVision);
}
#endif

void main()
{
#if defined( LENS_DROPS )
	vec3 color = SceneThroughDrops(u_ScreenMap, var_TexCoord);
#else
	vec3 color = texture(u_ScreenMap, var_TexCoord).rgb;
#endif
	color = AdjustColorLevels(color);
	color = ApplyColorAccent(color);
#if defined( NIGHT_VISION )
	color = ApplyNightVision(color);
#endif
	color = AdjustBrightness(color);
	color = AdjustSaturation(color);
	color = AdjustContrast(color);
	color = ApplyFilmGrain(color);
	color = ApplyVignette(color);
	color = ConvertLinearToSRGB(color); // gamma-correction
	gl_FragColor = vec4(color, 1.0);
}
