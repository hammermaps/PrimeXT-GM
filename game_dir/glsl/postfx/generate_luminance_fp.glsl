/*
generate_luminance_fp.glsl - Luminance extraction shader for automatic exposure correction
Copyright (C) 2021 SNMetamorph

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/

#include "mathlib.h"

uniform sampler2D	u_ScreenMap;
uniform vec2		u_ScreenSizeInv;

varying vec2		var_TexCoord;

float GetLogLuminance(vec3 source)
{
	float lum = min(GetLuminance(source), 65504.0); // FP16 overflow is Inf
	// Unlike L/(1+L), log2 stays distinguishable from its asymptote for large
	// HDR values. Averaging it produces a geometric-mean exposure meter.
	return log2(max(lum, 0.0001));
}

void main()
{
	// Level 0 only: the smaller mips of the scene still hold the last bloom.
	float samples[4];
	vec2 pixelOffset = u_ScreenSizeInv;
	vec3 sourceColor = textureLod(u_ScreenMap, var_TexCoord, 0.0).xyz;
	float weight = 1.05 - 0.2 * length(var_TexCoord - vec2(0.5, 0.5));

	samples[0] = GetLogLuminance(weight * sourceColor);
	samples[1] = GetLogLuminance(weight * textureLod(u_ScreenMap, var_TexCoord + vec2(pixelOffset.x, 0), 0.0).xyz);
	samples[2] = GetLogLuminance(weight * textureLod(u_ScreenMap, var_TexCoord + vec2(0, pixelOffset.y), 0.0).xyz);
	samples[3] = GetLogLuminance(weight * textureLod(u_ScreenMap, var_TexCoord + pixelOffset, 0.0).xyz);

	float luminance = (samples[0] + samples[1] + samples[2] + samples[3]) / 4.0;
	gl_FragColor = vec4(luminance, min(GetLuminance(sourceColor), 65504.0), 0.0, 0.0);
}
