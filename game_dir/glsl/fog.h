/*
fog.h - fog implementation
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

#ifndef FOG_H
#define FOG_H

uniform vec2 u_FogRange; // distance without fog, height of the fog on the sky

// part of the light that passes the fog
float FogVisibility(vec4 fogParams, float dist)
{
	return saturate(exp2(-fogParams.w * max(dist - u_FogRange.x, 0.0)));
}

vec3 CalculateFog(vec3 inputColor, vec4 fogParams, float dist)
{
	return mix(fogParams.rgb, inputColor, FogVisibility(fogParams, dist));
}

// the sky is seen through a layer of fog, it gets clearer upwards
vec3 CalculateSkyFog(vec3 inputColor, vec4 fogParams, vec3 viewDir)
{
	return CalculateFog(inputColor, fogParams, u_FogRange.y / max(viewDir.z, 0.0001));
}

#endif // FOG_H
