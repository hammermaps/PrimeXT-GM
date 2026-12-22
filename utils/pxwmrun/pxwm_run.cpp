/*
 * pxwmrun - load, validate, inspect, render and trace a PXWM world prototype.
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "worldformat/pxwm_runtime.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace
{
	constexpr double kPi = 3.14159265358979323846;

	bool ParseVec3(const char *text, double out[3])
	{
		if (!text) return false;
		return std::sscanf(text, " %lf , %lf , %lf", &out[0], &out[1], &out[2]) == 3;
	}

	void Usage(const char *argv0)
	{
		std::fprintf(stderr,
			"usage: %s <map.pxwm> [options]\n"
			"  --render <out.ppm>       render a reference image\n"
			"  --width <n> --height <n> render dimensions (default 320x240)\n"
			"  --camera <x,y,z>         camera position\n"
			"  --look <x,y,z>           look-at target (derives yaw/pitch)\n"
			"  --yaw <deg> --pitch <deg> explicit camera angles\n"
			"  --fov <deg>              horizontal field of view (default 75)\n"
			"  --trace <x1,y1,z1,x2,y2,z2>  collision trace\n", argv0);
	}
}

int main(int argc, char **argv)
{
	if (argc < 2)
	{
		Usage(argv[0]);
		return 2;
	}
	const char *map_path = argv[1];
	std::string render_path;
	int width = 320, height = 240;
	double camera_pos[3] = { 0, 0, 0 };
	double look_pos[3] = { 0, 0, 0 };
	bool have_camera = false, have_look = false, have_yaw = false, have_pitch = false;
	double yaw = 0.0, pitch = 0.0, fov = 75.0;
	bool do_trace = false;
	double trace_start[3] = {}, trace_end[3] = {};

	for (int i = 2; i < argc; ++i)
	{
		const char *arg = argv[i];
		auto need = [&](const char *name) -> const char *
		{
			if (i + 1 >= argc)
			{
				std::fprintf(stderr, "pxwmrun: %s requires a value\n", name);
				return nullptr;
			}
			return argv[++i];
		};
		if (std::strcmp(arg, "--render") == 0)
		{
			const char *v = need("--render");
			if (!v) return 2;
			render_path = v;
		}
		else if (std::strcmp(arg, "--width") == 0)
		{
			const char *v = need("--width");
			if (!v) return 2;
			width = std::atoi(v);
		}
		else if (std::strcmp(arg, "--height") == 0)
		{
			const char *v = need("--height");
			if (!v) return 2;
			height = std::atoi(v);
		}
		else if (std::strcmp(arg, "--camera") == 0)
		{
			const char *v = need("--camera");
			if (!v || !ParseVec3(v, camera_pos))
			{
				std::fprintf(stderr, "pxwmrun: invalid --camera value (expected x,y,z)\n");
				return 2;
			}
			have_camera = true;
		}
		else if (std::strcmp(arg, "--look") == 0)
		{
			const char *v = need("--look");
			if (!v || !ParseVec3(v, look_pos))
			{
				std::fprintf(stderr, "pxwmrun: invalid --look value (expected x,y,z)\n");
				return 2;
			}
			have_look = true;
		}
		else if (std::strcmp(arg, "--yaw") == 0)
		{
			const char *v = need("--yaw");
			if (!v) return 2;
			yaw = std::atof(v);
			have_yaw = true;
		}
		else if (std::strcmp(arg, "--pitch") == 0)
		{
			const char *v = need("--pitch");
			if (!v) return 2;
			pitch = std::atof(v);
			have_pitch = true;
		}
		else if (std::strcmp(arg, "--fov") == 0)
		{
			const char *v = need("--fov");
			if (!v) return 2;
			fov = std::atof(v);
		}
		else if (std::strcmp(arg, "--trace") == 0)
		{
			const char *v = need("--trace");
			double p[6] = {};
			if (!v || std::sscanf(v, " %lf , %lf , %lf , %lf , %lf , %lf",
					&p[0], &p[1], &p[2], &p[3], &p[4], &p[5]) != 6)
			{
				std::fprintf(stderr, "pxwmrun: invalid --trace value (expected x1,y1,z1,x2,y2,z2)\n");
				return 2;
			}
			for (int a = 0; a < 3; ++a)
			{
				trace_start[a] = p[a];
				trace_end[a] = p[a + 3];
			}
			do_trace = true;
		}
		else
		{
			std::fprintf(stderr, "pxwmrun: unknown option %s\n", arg);
			Usage(argv[0]);
			return 2;
		}
	}

	pxwm::RuntimeWorld runtime;
	std::string error;
	if (!runtime.LoadFromFile(map_path, error))
	{
		std::fprintf(stderr, "INVALID: %s\n", error.c_str());
		return 1;
	}
	std::fputs(runtime.Describe().c_str(), stdout);

	if (!have_camera)
	{
		// Default: stand near the world min corner and look at the center.
		const pxwm::Info &info = runtime.world().info;
		for (int a = 0; a < 3; ++a)
		{
			camera_pos[a] = info.world_min[a] + (info.world_max[a] - info.world_min[a]) * 0.25;
			look_pos[a] = (info.world_min[a] + info.world_max[a]) * 0.5;
		}
		have_look = true;
	}
	if (have_look && !have_yaw)
	{
		const double dx = look_pos[0] - camera_pos[0];
		const double dy = look_pos[1] - camera_pos[1];
		const double dz = look_pos[2] - camera_pos[2];
		const double horiz = std::sqrt(dx * dx + dy * dy);
		yaw = std::atan2(dy, dx) * 180.0 / kPi;
		pitch = std::atan2(dz, horiz > 1e-9 ? horiz : 1e-9) * 180.0 / kPi;
		have_yaw = have_pitch = true;
	}
	(void)have_pitch;

	if (do_trace)
	{
		pxwm::TraceResult tr;
		if (!runtime.TraceLine(trace_start, trace_end, tr, error))
		{
			std::fprintf(stderr, "trace failed: %s\n", error.c_str());
			return 1;
		}
		if (tr.hit)
		{
			std::printf("trace: hit cell=%llu owner=%llu material=%u fraction=%.6f point=(%.4f,%.4f,%.4f) normal=(%.4f,%.4f,%.4f)\n",
				(unsigned long long)tr.cell_id, (unsigned long long)tr.owner_id, tr.material_id,
				tr.fraction, tr.point[0], tr.point[1], tr.point[2], tr.normal[0], tr.normal[1], tr.normal[2]);
		}
		else
		{
			std::printf("trace: no hit\n");
		}
	}

	if (!render_path.empty())
	{
		pxwm::RenderCamera cam;
		for (int a = 0; a < 3; ++a)
			cam.origin[a] = camera_pos[a];
		cam.yaw = yaw;
		cam.pitch = pitch;
		cam.fov_x = fov;
		cam.width = width;
		cam.height = height;
		pxwm::RenderTarget target;
		if (!runtime.Render(cam, target, error))
		{
			std::fprintf(stderr, "render failed: %s\n", error.c_str());
			return 1;
		}
		if (!pxwm::WritePpm(target, render_path, error))
		{
			std::fprintf(stderr, "PPM write failed: %s\n", error.c_str());
			return 1;
		}
		std::printf("render: %dx%d triangles_rasterized=%llu pixels=%llu cells_touched=%u -> %s\n",
			target.width, target.height,
			(unsigned long long)target.stats.triangles_rasterized,
			(unsigned long long)target.stats.pixels_covered,
			target.stats.cells_touched, render_path.c_str());
	}
	return 0;
}
