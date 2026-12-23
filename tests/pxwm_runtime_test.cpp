/*
 * PXWM runtime prototype regression test (Phase 2 / AP-4 slice).
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Build/run:
 *   g++ -std=c++17 -fsanitize=address -Icommon \
 *       -Iexternal/vcpkg/installed/x64-linux/include \
 *       tests/pxwm_runtime_test.cpp common/worldformat/pxwm.cpp \
 *       common/worldformat/pxwm_runtime.cpp \
 *       external/vcpkg/installed/x64-linux/lib/liblz4.a -o pxwm_runtime_test
 *   ./pxwm_runtime_test <fixture.pxwm> [render.ppm]
 */
#include "worldformat/pxwm.h"
#include "worldformat/pxwm_runtime.h"
#include "pxwm_fixture.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace
{
	int g_failures = 0;

	void Check(bool condition, const char *expr, int line)
	{
		if (!condition)
		{
			++g_failures;
			std::fprintf(stderr, "FAIL line %d: %s\n", line, expr);
		}
	}

#define CHECK(x) Check((x), #x, __LINE__)

	bool Near(double a, double b, double eps = 1e-3)
	{
		return std::fabs(a - b) <= eps;
	}

	pxwm::RenderCamera MakeCamera(const double origin[3], const double target[3])
	{
		pxwm::RenderCamera cam;
		for (int a = 0; a < 3; ++a)
			cam.origin[a] = origin[a];
		const double dx = target[0] - origin[0];
		const double dy = target[1] - origin[1];
		const double dz = target[2] - origin[2];
		const double horiz = std::sqrt(dx * dx + dy * dy);
		cam.yaw = std::atan2(dy, dx) * 180.0 / 3.14159265358979323846;
		cam.pitch = std::atan2(dz, std::max(horiz, 1e-9)) * 180.0 / 3.14159265358979323846;
		return cam;
	}
}

int main(int argc, char **argv)
{
	if (argc < 2)
	{
		std::fprintf(stderr, "usage: %s <fixture.pxwm> [render.ppm]\n", argv[0]);
		return 2;
	}
	const std::string fixture_path = argv[1];
	const std::string render_path = argc > 2 ? argv[2] : std::string();

	pxwm::WriteOptions options;
	options.compress = true;
	pxwm::World fixture = pxwm_test_fixture::MakeWorld();
	std::string error;
	if (!pxwm::WriteFile(fixture, fixture_path, error, &options))
	{
		std::fprintf(stderr, "fixture write failed: %s\n", error.c_str());
		return 1;
	}

	pxwm::RuntimeWorld runtime;
	if (!runtime.LoadFromFile(fixture_path, error))
	{
		std::fprintf(stderr, "runtime load failed: %s\n", error.c_str());
		return 1;
	}
	CHECK(runtime.stats().cells == 2);
	CHECK(runtime.stats().meshes == 3);
	CHECK(runtime.stats().render_triangles > 1000);
	CHECK(runtime.stats().collision_shapes == 3);
	CHECK(runtime.stats().entities == 1);
	CHECK(runtime.stats().lights == 1);
	CHECK(runtime.stats().patches == 1);

	const pxwm::Cell *left = nullptr, *right = nullptr;
	const double lpoint[3] = { 3500, 2000, 100 };
	const double rpoint[3] = { 4500, 2000, 100 };
	CHECK(runtime.CellForPoint(lpoint, &left));
	CHECK(runtime.CellForPoint(rpoint, &right));
	CHECK(left != nullptr && right != nullptr && left->id != right->id);
	if (left && right)
	{
		// World <-> cell-local transform roundtrip.
		const double world[3] = { 4608.5, 2048.25, 512.75 };
		float local[3] = {};
		CHECK(runtime.WorldToLocal(right->id, world, local, error));
		CHECK(Near(local[0], 512.5, 0.01));
		CHECK(Near(local[1], 2048.25, 0.01));
		CHECK(Near(local[2], 512.75, 0.01));
		double back[3] = {};
		CHECK(runtime.LocalToWorld(right->id, local, back, error));
		for (int a = 0; a < 3; ++a)
			CHECK(Near(back[a], world[a], 0.01));
	}

	// Collision: floor in both cells and cross-cell curved wall collision in the right cell.
	pxwm::TraceResult hit;
	const double start[3] = { 3500, 2000, 500 };
	const double end[3] = { 3500, 2000, -100 };
	CHECK(runtime.TraceLine(start, end, hit, error));
	CHECK(hit.hit && Near(hit.point[2], 0.0) && hit.cell_id == left->id);
	const double rstart[3] = { 4500, 2000, 500 };
	const double rend[3] = { 4500, 2000, -100 };
	pxwm::TraceResult rhit;
	CHECK(runtime.TraceLine(rstart, rend, rhit, error));
	CHECK(rhit.hit && rhit.cell_id == right->id);
	const double w0[3] = { 3500, 1200, 250 };
	const double w1[3] = { 4900, 1200, 250 };
	pxwm::TraceResult whit;
	CHECK(runtime.TraceLine(w0, w1, whit, error));
	CHECK(whit.hit);
	CHECK(whit.cell_id == right->id);
	CHECK(whit.material_id == 2);
	CHECK(whit.point[0] > 4096.0 && whit.point[0] < 4900.0);
	const double miss0[3] = { 3500, 2000, 500 };
	const double miss1[3] = { 3500, 2000, 100 };
	pxwm::TraceResult miss;
	CHECK(runtime.TraceLine(miss0, miss1, miss, error));
	CHECK(!miss.hit);

	// Reference render: camera stands in the left cell and looks across the
	// x=4096 cell boundary at the floor and curved wall in both cells.
	pxwm::RenderCamera cam = MakeCamera((const double[3]){ 3300, 2700, 700 }, (const double[3]){ 4600, 1300, 220 });
	cam.width = 320;
	cam.height = 240;
	cam.fov_x = 75.0;
	pxwm::RenderTarget target;
	CHECK(runtime.Render(cam, target, error));
	CHECK(target.width == 320 && target.height == 240);
	CHECK(target.rgb.size() == size_t(320 * 240 * 3));
	CHECK(target.stats.triangles_total > 1000);
	CHECK(target.stats.triangles_submitted > 1000);
	CHECK(target.stats.triangles_rasterized > 100);
	CHECK(target.stats.pixels_covered > 3000);
	CHECK(target.stats.cells_touched == 2);
	uint64_t non_bg = 0, blue_pixels = 0, neutral_pixels = 0;
	for (size_t i = 0; i < target.rgb.size(); i += 3)
	{
		const int r = target.rgb[i + 0], g = target.rgb[i + 1], b = target.rgb[i + 2];
		if (r == 10 && g == 12 && b == 18)
			continue;
		++non_bg;
		if (b > r + 18 && b > g + 4)
			++blue_pixels;
		if (r >= b + 4 && r >= g - 4)
			++neutral_pixels;
	}
	CHECK(non_bg > 3000);
	CHECK(blue_pixels > 50);
	CHECK(neutral_pixels > 200);

	const std::string description = runtime.Describe();
	CHECK(description.find("cells=2") != std::string::npos);
	CHECK(description.find("collision_shapes=3") != std::string::npos);
	if (!render_path.empty())
	{
		CHECK(pxwm::WritePpm(target, render_path, error));
		FILE *f = std::fopen(render_path.c_str(), "rb");
		CHECK(f != nullptr);
		if (f)
		{
			char magic[3] = {};
			CHECK(std::fread(magic, 1, 2, f) == 2 && std::memcmp(magic, "P6", 2) == 0);
			std::fclose(f);
		}
	}

	// Visibility chunk: when the camera cell has a VISI entry, cells outside the
	// list must not be submitted to the reference renderer.
	if (left && right)
	{
		pxwm::World vis_world = pxwm_test_fixture::MakeWorld();
		pxwm::CellVisibility cv;
		cv.cell_id = left->id;
		cv.visible_cells.push_back(left->id);
		vis_world.visibility.push_back(cv);
		std::vector<uint8_t> vis_bytes;
		CHECK(pxwm::WriteBytes(vis_world, vis_bytes, error, &options));
		pxwm::RuntimeWorld vis_runtime;
		CHECK(vis_runtime.LoadFromBytes(vis_bytes.data(), vis_bytes.size(), error));
		pxwm::RenderTarget vis_target;
		CHECK(vis_runtime.Render(cam, vis_target, error));
		CHECK(vis_target.stats.cells_touched == 1);
		CHECK(vis_target.stats.pixels_covered > 500);
	}

	// LPRB probe adds SH ambient contribution to reference shading.
	if (left)
	{
		pxwm::World probe_world = pxwm_test_fixture::MakeWorld();
		pxwm::LightProbe probe;
		probe.cell_id = left->id;
		for (int a = 0; a < 3; ++a)
			probe.position[a] = (probe_world.cells[0].local_min[a] + probe_world.cells[0].local_max[a]) * 0.5f;
		for (int a = 0; a < 3; ++a)
			probe.sh[0][a] = 2.0f;
		probe_world.light_probes.push_back(probe);
		std::vector<uint8_t> probe_bytes;
		CHECK(pxwm::WriteBytes(probe_world, probe_bytes, error, &options));
		pxwm::RuntimeWorld probe_runtime;
		CHECK(probe_runtime.LoadFromBytes(probe_bytes.data(), probe_bytes.size(), error));
		pxwm::RenderTarget probe_target;
		CHECK(probe_runtime.Render(cam, probe_target, error));
		CHECK(probe_target.rgb != target.rgb);
	}

	// LMAP LDR page/binding replaces part of shading with static texel color.
	if (left)
	{
		pxwm::World lmap_world = pxwm_test_fixture::MakeWorld();
		pxwm::LightmapPage page;
		page.cell_id = left->id;
		page.local_index = 0;
		page.width = 1;
		page.height = 1;
		page.format = 0;
		page.data.assign(3, 255);
		lmap_world.lightmap_pages.push_back(page);
		pxwm::LightmapBinding binding;
		binding.cell_id = left->id;
		binding.material_id = 0;
		binding.owner_id = 0;
		binding.page_index = 0;
		binding.uv_min[0] = 0; binding.uv_min[1] = 0;
		binding.uv_max[0] = 1; binding.uv_max[1] = 1;
		lmap_world.lightmap_bindings.push_back(binding);
		std::vector<uint8_t> lmap_bytes;
		CHECK(pxwm::WriteBytes(lmap_world, lmap_bytes, error, &options));
		pxwm::RuntimeWorld lmap_runtime;
		CHECK(lmap_runtime.LoadFromBytes(lmap_bytes.data(), lmap_bytes.size(), error));
		pxwm::RenderTarget lmap_target;
		CHECK(lmap_runtime.Render(cam, lmap_target, error));
		CHECK(lmap_target.rgb != target.rgb);
	}

	// LMAP HDR RGB16F page is accepted by the runtime and changes shading.
	if (left)
	{
		pxwm::World lmap_world = pxwm_test_fixture::MakeWorld();
		pxwm::LightmapPage page;
		page.cell_id = left->id;
		page.local_index = 0;
		page.width = 1;
		page.height = 1;
		page.format = pxwm::kLightmapFormatHdrRgb16f;
		page.data.resize(6);
		for (int c = 0; c < 3; ++c)
		{
			const uint16_t half = pxwm::EncodeLightmapHalf(2.5f);
			page.data[size_t(c) * 2] = uint8_t(half & 0xff);
			page.data[size_t(c) * 2 + 1] = uint8_t(half >> 8);
		}
		lmap_world.lightmap_pages.push_back(page);
		pxwm::LightmapBinding binding;
		binding.cell_id = left->id;
		binding.material_id = 0;
		binding.owner_id = 0;
		binding.page_index = 0;
		binding.uv_min[0] = 0; binding.uv_min[1] = 0;
		binding.uv_max[0] = 1; binding.uv_max[1] = 1;
		lmap_world.lightmap_bindings.push_back(binding);
		std::vector<uint8_t> lmap_bytes;
		CHECK(pxwm::WriteBytes(lmap_world, lmap_bytes, error, &options));
		pxwm::RuntimeWorld lmap_runtime;
		CHECK(lmap_runtime.LoadFromBytes(lmap_bytes.data(), lmap_bytes.size(), error));
		pxwm::RenderTarget hdr_target;
		CHECK(lmap_runtime.Render(cam, hdr_target, error));
		CHECK(hdr_target.rgb != target.rgb);
	}

	// PATC-only world: patch chunks must tessellate and render even without a
	// pre-tessellated GEOM mesh or collision shape.
	{
		pxwm::World patch_only = pxwm_test_fixture::MakeWorld();
		patch_only.meshes.clear();
		patch_only.collision_shapes.clear();
		std::vector<uint8_t> patch_bytes;
		CHECK(pxwm::WriteBytes(patch_only, patch_bytes, error, &options));
		pxwm::RuntimeWorld patch_runtime;
		CHECK(patch_runtime.LoadFromBytes(patch_bytes.data(), patch_bytes.size(), error));
		CHECK(patch_runtime.stats().patches == 1);
		CHECK(patch_runtime.stats().meshes == 0);
		CHECK(patch_runtime.stats().render_triangles > 100);
		pxwm::RenderCamera patch_cam = MakeCamera((const double[3]){ 3300, 2700, 700 }, (const double[3]){ 4600, 1300, 220 });
		patch_cam.width = 320;
		patch_cam.height = 240;
		patch_cam.fov_x = 75.0;
		pxwm::RenderTarget patch_target;
		CHECK(patch_runtime.Render(patch_cam, patch_target, error));
		CHECK(patch_target.stats.triangles_rasterized > 0);
		CHECK(patch_target.stats.pixels_covered > 500);
		uint64_t patch_blue = 0;
		for (size_t i = 0; i < patch_target.rgb.size(); i += 3)
		{
			const int r = patch_target.rgb[i + 0], g = patch_target.rgb[i + 1], b = patch_target.rgb[i + 2];
			if (b > r + 18 && b > g + 4)
				++patch_blue;
		}
		CHECK(patch_blue > 50);
		CHECK(patch_target.stats.cells_touched == 1);
	}

	if (g_failures != 0)
	{
		std::fprintf(stderr, "%d PXWM runtime test assertion(s) failed\n", g_failures);
		return 1;
	}
	std::printf("%s", description.c_str());
	std::printf("render: triangles_rasterized=%llu pixels=%llu cells_touched=%u blue=%llu neutral=%llu\n",
		(unsigned long long)target.stats.triangles_rasterized,
		(unsigned long long)target.stats.pixels_covered,
		target.stats.cells_touched,
		(unsigned long long)blue_pixels,
		(unsigned long long)neutral_pixels);
	std::printf("PXWM runtime prototype tests passed\n");
	return 0;
}
