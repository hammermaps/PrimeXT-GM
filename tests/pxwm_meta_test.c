/*
 * Standalone C test for the engine-facing PXWM metadata reader.
 * Build (Linux): cc -std=c11 -Wall -Wextra -fsanitize=address \
 *   -Icommon tests/pxwm_meta_test.c common/worldformat/pxwm_meta.c -lm -o pxwm_meta_test
 * Run: ./pxwm_meta_test <file.pxwm>
 */
#include "worldformat/pxwm_meta.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

int main(int argc, char **argv)
{
	FILE *f;
	long length;
	unsigned char *data;
	pxwm_meta_t meta;
	char error[256];

	if (argc < 2)
	{
		fprintf(stderr, "usage: %s <file.pxwm>\n", argv[0]);
		return 2;
	}
	f = fopen(argv[1], "rb");
	if (!f) { perror("fopen"); return 2; }
	fseek(f, 0, SEEK_END);
	length = ftell(f);
	fseek(f, 0, SEEK_SET);
	if (length <= 0) { fclose(f); return 2; }
	data = (unsigned char *)malloc((size_t)length);
	if (!data) { fclose(f); return 2; }
	if (fread(data, 1, (size_t)length, f) != (size_t)length) { fclose(f); free(data); return 2; }
	fclose(f);

	CHECK(PXWM_MetaLoad(data, (size_t)length, &meta, error, sizeof(error)));
	if (failures)
	{
		fprintf(stderr, "meta load error: %s\n", error);
		free(data);
		return 1;
	}
	CHECK(meta.version_major == 1);
	CHECK(meta.chunk_count > 0);
	CHECK(meta.cell_size == 4096 || meta.cell_size == 1024 || meta.cell_size == 2048
		|| meta.cell_size == 8192 || meta.cell_size == 16384 || meta.cell_size == 32768);
	CHECK(meta.world_max[0] >= meta.world_min[0]);
	CHECK(meta.cell_count > 0);
	CHECK(meta.string_count > 0);
	CHECK(meta.material_count > 0);
	CHECK(meta.entities != NULL);
	CHECK(strstr(meta.entities, "\"classname\"") != NULL);
	CHECK(strstr(meta.entities, "\"pxwm_id\"") != NULL);
	CHECK(strchr(meta.entities, '{') != NULL && strchr(meta.entities, '}') != NULL);
	if (meta.material_count > 0)
		CHECK(meta.material_names != NULL && meta.material_names[0] != NULL && meta.material_names[0][0] != '\0');

	/* Malformed input must fail cleanly. */
	{
		pxwm_meta_t bad;
		CHECK(!PXWM_MetaLoad(data, 16, &bad, error, sizeof(error)));
		CHECK(!PXWM_MetaLoad(NULL, 0, &bad, error, sizeof(error)));
	}

	PXWM_MetaFree(&meta);
	free(data);
	if (failures)
	{
		fprintf(stderr, "PXWM meta prototype tests FAILED (%d)\n", failures);
		return 1;
	}
	printf("PXWM meta prototype tests passed\n");
	return 0;
}
