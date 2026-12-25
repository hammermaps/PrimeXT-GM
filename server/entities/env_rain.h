/*
env_rain.h - rain VFX implementation from Paranoia 1
Copyright (C) 2004 BUzer

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/

#pragma once
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "env_weather.h"

// Without the keys of Paranoia or with an intensity, it is a rain that can be turned on and off.
// Otherwise, it only allows the rain of env_rainmodify.
class CEnvRain : public CBaseWeather
{
	DECLARE_CLASS(CEnvRain, CBaseWeather);
public:
	void KeyValue(KeyValueData *pkvd);
	bool IsWeather( void ) override;

	DECLARE_DATADESC();

private:
	bool	m_bAllowsRain;
};
