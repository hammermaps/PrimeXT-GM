/*
 * pxwmdump - validate and dump PrimeXT World Map (.pxwm) files.
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "worldformat/pxwm.h"

#include <cstdio>
#include <string>

int main(int argc, char **argv)
{
	if (argc != 2)
	{
		std::fprintf(stderr, "usage: %s <map.pxwm>\n", argv[0]);
		return 2;
	}
	pxwm::World world;
	std::string error;
	if (!pxwm::ParseFile(argv[1], world, error))
	{
		std::fprintf(stderr, "INVALID: %s\n", error.c_str());
		return 1;
	}
	std::string summary;
	if (!pxwm::DumpWorld(world, world.source_chunks.empty() ? nullptr : world.source_chunks.data(),
			world.source_chunks.size(), summary, error))
	{
		std::fprintf(stderr, "DUMP FAILED: %s\n", error.c_str());
		return 1;
	}
	std::fputs(summary.c_str(), stdout);
	for (const pxwm::Entity &entity : world.entities)
	{
		const std::string *targetname = nullptr;
		for (const auto &kv : entity.keyvalues)
		{
			if (kv.first == "targetname")
			{
				targetname = &kv.second;
				break;
			}
		}
		if (!targetname)
			continue;
		std::printf("  orientation id=%llu classname=%s targetname=%s angles=(%g,%g,%g)\n",
			(unsigned long long)entity.id, entity.classname.c_str(), targetname->c_str(),
			entity.angles[0], entity.angles[1], entity.angles[2]);
	}
	return 0;
}
