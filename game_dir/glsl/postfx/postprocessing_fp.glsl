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
uniform vec2		u_NightVision;	// 0 to 1 while the goggles switch, strength of the faults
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
// Light amplifier with the faults of a tube display: static of the sensor, raster
// lines, a bar that runs down and lines that jump for a moment.
float NightHash(vec2 p)
{
	// without sin(), that one shows stripes with large numbers
	vec3 q = fract(vec3(p.xyx) * 0.1031);
	q += dot(q, q.yzx + 33.33);
	return fract((q.x + q.y) * q.z);
}

// the static changes in steps, like the animated overlay of Opposing Force
float NightStep(float rate)
{
	return mod(floor(u_RealTime * rate), 997.0);
}

// thin bands which are torn for a few frames, 0 elsewhere
float NightTear(float row)
{
	float time = NightStep(14.0);
	float band = floor(row / 6.0);
	float chance = NightHash(vec2(band, time));
	return chance > 1.0 - 0.012 * u_NightVision.y ? NightHash(vec2(time, band)) - 0.5 : 0.0;
}

// to be added to the texture coordinate of the scene
vec2 NightVisionShift()
{
	return vec2(NightTear(gl_FragCoord.y) * 0.02 * u_NightVision.x, 0.0);
}

// dark places gain the most, bright ones burn out
vec3 ApplyNightVision(vec3 color)
{
	float strength = u_NightVision.y;
	// much static while the tube starts or stops
	float burst = 1.0 + 4.0 * (1.0 - u_NightVision.x);
	float light = GetLuminance(color);
	float gained = 1.0 - exp(-light * 7.0);

	vec2 cell = floor(gl_FragCoord.xy * 0.5);
	float frame = NightStep(20.0);
	float grain = NightHash(cell + floor(vec2(NightHash(vec2(frame, 1.0)), NightHash(vec2(frame, 2.0))) * 512.0)) - 0.5;
	gained += grain * 0.14 * strength * burst * (1.0 - gained * 0.7);

	// short bright strokes
	float tear = NightTear(gl_FragCoord.y);
	gained += step(0.001, abs(tear)) * (0.12 + 0.25 * NightHash(vec2(floor(gl_FragCoord.x / 23.0), gl_FragCoord.y))) * min(strength, 1.0);

	// raster of the display
	float line = step(1.0, mod(floor(gl_FragCoord.y), 3.0));
	gained *= mix(1.0 - 0.28 * min(strength, 1.0), 1.0, line);

	// a bar runs down every few seconds
	float bar = fract(var_TexCoord.y + u_RealTime * 0.23);
	gained += smoothstep(0.88, 0.97, bar) * (1.0 - smoothstep(0.97, 1.0, bar)) * 0.09 * strength;
	gained *= 1.0 + (NightHash(vec2(NightStep(30.0), 3.0)) - 0.5) * 0.07 * strength;

	float edge = 1.0 - smoothstep(0.35, 0.75, length(var_TexCoord - 0.5));
	vec3 tube = max(gained, 0.0) * vec3(0.18, 1.0, 0.22) + vec3(0.0, 0.004, 0.0);
	return mix(color, tube * mix(0.15, 1.0, edge), u_NightVision.x);
}
#endif

void main()
{
#if defined( LENS_DROPS )
	vec3 color = SceneThroughDrops(u_ScreenMap, var_TexCoord);
#else
#if defined( NIGHT_VISION )
	vec3 color = texture(u_ScreenMap, var_TexCoord + NightVisionShift()).rgb;
#else
	vec3 color = texture(u_ScreenMap, var_TexCoord).rgb;
#endif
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
