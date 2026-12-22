/*
 * PXWM C bridge regression test.
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Build:
 *   gcc -std=c11 -Icommon -c tests/pxwm_c_api_test.c -o pxwm_c_api_test.o
 *   g++ -std=c++17 -fsanitize=address pxwm_c_api_test.o \
 *       common/worldformat/pxwm.cpp common/worldformat/pxwm_runtime.cpp \
 *       common/worldformat/pxwm_c_api.cpp \
 *       build/vcpkg_installed/x64-linux/lib/liblz4.a -o pxwm_c_api_test
 *   ./pxwm_c_api_test <fixture.pxwm>
 */
#include "worldformat/pxwm_c_api.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int g_failures = 0;

static void Check(int condition, const char *expr, int line)
{
	if (!condition)
	{
		++g_failures;
		fprintf(stderr, "FAIL line %d: %s\n", line, expr);
	}
}

#define CHECK(x) Check((x), #x, __LINE__)

int main(int argc, char **argv)
{
	if (argc < 2)
	{
		fprintf(stderr, "usage: %s <fixture.pxwm>\n", argv[0]);
		return 2;
	}
	char error[256] = {};
	pxwm_world_t *world = pxwm_world_load_file(argv[1], error, sizeof(error));
	if (!world)
	{
		fprintf(stderr, "load failed: %s\n", error);
		return 1;
	}
	pxwm_world_info_t info;
	CHECK(pxwm_world_info(world, &info));
	CHECK(info.cells == 2);
	CHECK(info.entities == 1);
	CHECK(info.lights == 1);
	CHECK(info.patches == 1);
	CHECK(info.cell_size == 4096);
	CHECK(info.world_min[0] < info.world_max[0]);

	const double start[3] = { 3500.0, 2000.0, 500.0 };
	const double end[3] = { 3500.0, 2000.0, -100.0 };
	pxwm_trace_result_t hit;
	CHECK(pxwm_world_trace(world, start, end, &hit, error, sizeof(error)));
	CHECK(hit.hit == 1);
	CHECK(fabs(hit.point[2]) < 1e-3);
	CHECK(hit.cell_id != 0);

	CHECK(pxwm_world_entity_count(world) == 1);
	const char *classname = NULL;
	double origin[3] = {};
	float angles[3] = {};
	uint64_t cell_id = 0, id = 0;
	CHECK(pxwm_world_entity_info(world, 0, &classname, origin, angles, &cell_id, &id));
	CHECK(classname != NULL && classname[0] != '\0');
	CHECK(id != 0);
	CHECK(pxwm_world_entity_value(world, 0, "_light") != NULL);
	CHECK(pxwm_world_entity_value(world, 0, "missing_key") == NULL);
	CHECK(!pxwm_world_entity_info(world, 5, &classname, origin, angles, &cell_id, &id));
	pxwm_world_free(world);

	error[0] = '\0';
	CHECK(pxwm_world_load_file("/nonexistent/pxwm_c_api_missing.pxwm", error, sizeof(error)) == NULL);
	CHECK(error[0] != '\0');
	CHECK(pxwm_world_load_bytes(NULL, 0, error, sizeof(error)) == NULL);
	CHECK(pxwm_world_entity_count(NULL) == 0);
	CHECK(pxwm_world_info(NULL, &info) == 0);

	if (g_failures != 0)
	{
		fprintf(stderr, "%d PXWM C API test assertion(s) failed\n", g_failures);
		return 1;
	}
	printf("PXWM C API tests passed\n");
	return 0;
}
