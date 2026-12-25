/*
material.cpp - material description for both client and server
Copyright (C) 2015 Uncle Mike

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/

#include "material.h"
#include "material_set.h"
#include "filesystem_utils.h"
#include <memory>
#include <unordered_map>

#ifndef CLIENT_DLL
#include "extdll.h"
#include "util.h"
#else
#include "hud.h"
#include "utils.h"
#endif

#include "stringlib.h"
#include "com_model.h"

static const char *MATERIALS_DEF = "scripts/materials.def";
static const char *MATERIALS_JSON = "features/materials.json";
static const char *TEXTURE_TYPES = "sound/materials.txt";

// filled once, the strings of com_matdef point into the set
static std::unique_ptr<CMaterialSet> com_materialset;
static std::vector<matdef_t> com_matdef;
static std::vector<matdesc_t> com_typedesc;	// one for each matdef: textures without an entry in *.mat
static matdef_t	*com_defaultmat;
static matdef_t	*com_builtin[MATDEF_BUILTIN_COUNT];
static config::ErrorList com_matdeferrors;

static matdesc_t **g_matDescList;
static int *g_matDescCount;
static std::unordered_map<std::string, int> com_matnames;	// lower case
static std::unordered_map<uint32_t, int> com_mathashes;

static_assert( MAX_MAT_SOUNDS == CMaterialSet::MAX_SOUNDS, "matdef_t must have room for all sounds" );

static std::string COM_MaterialKey( const char *name )
{
	std::string key( name );
	for( char &c : key )
		c = (char)tolower( (unsigned char)c );
	return key;
}

/*
==================
COM_FindMatdef

This function never failed
==================
*/
matdef_t *COM_FindMatdef( const char *name )
{
	const int index = com_materialset ? com_materialset->Find( name ) : -1;
	if( index >= 0 )
		return &com_matdef[index];

	ALERT( at_error, "material specific '%s' not found. forcing to default\n", name );

	return com_defaultmat;
}

/*
==================
GetLayerIndexForPoint

this function came from q3map2
==================
*/
static int COM_GetLayerIndexForPoint( mfaceinfo_t *land, const Vector &point )
{
	Vector	size;

	if( !land || !land->heightmap )
		return -1;

	for( int i = 0; i < 3; i++ )
		size[i] = ( land->maxs[i] - land->mins[i] );

	float s = ( point[0] - land->mins[0] ) / size[0];
	float t = ( land->maxs[1] - point[1] ) / size[1];

	int x = s * land->heightmap_width;
	int y = t * land->heightmap_height;

	x = bound( 0, x, ( land->heightmap_width - 1 ));
	y = bound( 0, y, ( land->heightmap_height - 1 ));

	return land->heightmap[y * land->heightmap_width + x];
}

/*
=================
COM_MatDefFromSurface

safe version to get matdef_t
=================
*/
matdef_t *COM_MatDefFromSurface(msurface_t *surf, const Vector &pointOnSurf)
{
	if (!surf || !surf->texinfo)
		return NULL;

	mtexinfo_t *tx = surf->texinfo;
	int layerNum = COM_GetLayerIndexForPoint(tx->faceinfo, pointOnSurf);

	if (layerNum != -1 && layerNum < MAX_LANDSCAPE_LAYERS)
	{
		// landscape support
		return tx->faceinfo->effects[layerNum];
	}

	if (!tx->texture || !tx->texture->material) {
		return NULL;
	}

	return surf->texinfo->texture->material->effects;
}

matdef_t *COM_DefaultMatdef()
{
	return com_defaultmat;
}

matdef_t *COM_BuiltinMatdef(matdef_builtin_e type)
{
	COM_InitMatdef(); // the client has not read the files yet if its renderer is off
	return com_builtin[type];
}

const char *COM_MatdefStepSound(const matdef_t *mat, bool leftFoot, int random)
{
	if (!mat || mat->num_step_sounds <= 0)
		return NULL;

	const int foot = (leftFoot && mat->num_step_sounds > 1) ? 1 : 0;
	const int count = (mat->num_step_sounds - foot + 1) / 2;
	return mat->step_sounds[foot + 2 * (random % count)];
}

const std::vector<std::string> &COM_MatdefErrors()
{
	return com_matdeferrors.Messages();
}

void COM_PrecacheMaterialsSounds()
{
#ifndef CLIENT_DLL
	for (const matdef_t &mat : com_matdef)
	{
		for (int i = 0; i < mat.num_step_sounds; i++)
			PRECACHE_SOUND((char *)mat.step_sounds[i]);
		for (int i = 0; i < mat.num_impact_sounds; i++)
			PRECACHE_SOUND((char *)mat.impact_sounds[i]);
	}
#endif
}

void COM_DumpMatdefs(const char *filter)
{
	for (const matdef_t &mat : com_matdef)
	{
		if (Q_strnicmp(mat.name, filter, Q_strlen(filter)))
			continue;

		ALERT(at_console, "%s: type \"%s\", decal %s, steps %g/%g every %d/%d ms, impact %g, attenuation %g, crowbar %g%s\n", mat.name, mat.types,
			mat.impact_decal, mat.step_volume[0], mat.step_volume[1], mat.step_time[0], mat.step_time[1],
			mat.impact_volume, mat.impact_attenuation, mat.crowbar_volume, mat.impact_sparks ? ", sparks" : "");
		for (int i = 0; i < mat.num_step_sounds; i++)
			ALERT(at_console, "    step %s\n", mat.step_sounds[i]);
		for (int i = 0; i < mat.num_impact_sounds; i++)
			ALERT(at_console, "    impact %s\n", mat.impact_sounds[i]);
	}
	ALERT(at_console, "%d materials, %d textures in %s, %d errors\n", (int)com_matdef.size(),
		com_materialset ? (int)com_materialset->TextureCount() : 0, TEXTURE_TYPES, (int)com_matdeferrors.Messages().size());
}

static bool COM_ReadTextFile(const char *path, std::string &text)
{
	std::vector<uint8_t> data;
	if (!fs::FileExists(path) || !fs::LoadFileToBuffer(path, data))
		return false;

	text.assign(data.begin(), data.end());
	return true;
}

// the engine takes a file with another extension, if the one from the script is missing
static bool COM_SoundExists(const std::string &sound)
{
	const std::string path = "sound/" + sound;
	if (fs::FileExists(path))
		return true;

	const std::string base = path.substr(0, path.find_last_of('.'));
	for (const char *extension : { ".wav", ".mp3", ".ogg", ".opus", ".flac" })
	{
		if (fs::FileExists(base + extension))
			return true;
	}
	return false;
}

template<size_t N>
static int COM_LinkStrings(const char *(&target)[N], const std::vector<std::string> &source)
{
	const size_t count = Q_min(source.size(), N - 1);
	for (size_t i = 0; i < count; i++)
		target[i] = source[i].c_str();
	return (int)count;
}

void COM_InitMatdef()
{
	if (com_materialset)
		return; // materials of a loaded map point to the definitions

	com_materialset = std::make_unique<CMaterialSet>(COM_SoundExists);

	std::string text;
	if (COM_ReadTextFile(MATERIALS_DEF, text))
		com_materialset->ReadDefinitions(text, MATERIALS_DEF, com_matdeferrors);
	else
		com_matdeferrors.Add(MATERIALS_DEF, 0, "cannot open the file, using built-in materials");
	if (COM_ReadTextFile(MATERIALS_JSON, text))
		com_materialset->ReadJson(text, MATERIALS_JSON, com_matdeferrors);
	if (COM_ReadTextFile(TEXTURE_TYPES, text))
		com_materialset->ReadTextureTypes(text);
	com_materialset->Finish();

	for (const std::string &message : com_matdeferrors.Messages())
		ALERT(at_error, "%s\n", message.c_str());

	for (const physical_material_t &source : com_materialset->Materials())
	{
		matdef_t mat = {};
		Q_strncpy(mat.name, source.name.c_str(), sizeof(mat.name));
		Q_strncpy(mat.types, source.types.c_str(), sizeof(mat.types));
		mat.impact_decal = source.decal.c_str();
		COM_LinkStrings(mat.impact_parts, source.parts);
		mat.num_impact_sounds = COM_LinkStrings(mat.impact_sounds, source.impactSounds);
		mat.num_step_sounds = COM_LinkStrings(mat.step_sounds, source.stepSounds);
		for (int i = 0; i < 2; i++)
		{
			mat.step_volume[i] = source.stepVolume[i];
			mat.step_time[i] = source.stepTime[i];
		}
		mat.impact_volume = source.impactVolume;
		mat.impact_attenuation = source.impactAttenuation;
		mat.crowbar_volume = source.crowbarVolume;
		mat.impact_sparks = source.impactSparks;
		com_matdef.push_back(mat);
	}

	com_defaultmat = &com_matdef[com_materialset->DefaultMaterial()];

	static const char *names[MATDEF_BUILTIN_COUNT] = { "slosh", "wade", "ladder", "flesh" };
	for (int i = 0; i < MATDEF_BUILTIN_COUNT; i++)
		com_builtin[i] = COM_FindMatdef(names[i]);

	for (matdef_t &mat : com_matdef)
	{
		com_typedesc.push_back(*COM_DefaultMatdesc());
		com_typedesc.back().effects = &mat;
	}

	ALERT(at_aiconsole, "%d materials, %d texture types\n", (int)com_matdef.size(), (int)com_materialset->TextureCount());
}

matdesc_t *COM_DefaultMatdesc()
{
	static matdesc_t defmat;
	if (!defmat.name[0])
	{
		// initialize default material
		Q_strncpy( defmat.name, "*default", sizeof( defmat.name ));
		defmat.detailmap[0] = '\0';
		defmat.detailScale[0] = 10.0f;
		defmat.detailScale[1] = 10.0f;
		defmat.aberrationScale = 0.0f;
		defmat.reflectScale = 0.0f;
		defmat.refractScale = 0.0f;
		defmat.reliefScale = 0.0f;
		defmat.smoothness = DEFAULT_SMOOTHNESS; 
		defmat.effects = COM_DefaultMatdef();
	}
	return &defmat;
}

// index of the matdef for a texture that has no material in *.mat, -1 if it is unknown
static int COM_TextureType(const char *texName)
{
	// names of model textures have a path, sound/materials.txt is only for the world
	if (!com_materialset || Q_strchr(texName, '/'))
		return -1;
	return com_materialset->FindTexture(texName);
}

static matdef_t *COM_MatdefForTexture(const char *texName)
{
	const int index = COM_TextureType(texName);
	return index >= 0 ? &com_matdef[index] : COM_DefaultMatdef();
}

void COM_LoadMaterials(const char *path)
{
	ALERT(at_aiconsole, "COM_LoadMaterials: parsing file %s\n", path);

#if CLIENT_DLL
	char *afile = (char *)gEngfuncs.COM_LoadFile( (char *)path, 5, NULL );
#else
	char *afile = (char *)LOAD_FILE( (char *)path, NULL );
#endif

	if (!afile)
	{
		ALERT(at_error, "COM_LoadMaterials: cannot open file %s\n", path);
		return;
	}

	matdesc_t *&matlist = *g_matDescList;
	int &matcount = *g_matDescCount;
	matdesc_t *oldmaterials = matlist;
	int oldcount = matcount;
	char *pfile = afile;
	char token[256];
	int depth = 0;
	float flValue;

	// count materials
	while (pfile != NULL)
	{
		pfile = COM_ParseFile(pfile, token);
		if (!pfile) break;

		if (Q_strlen(token) > 1)
			continue;

		if (token[0] == '{')
		{
			depth++;
		}
		else if (token[0] == '}')
		{
			matcount++;
			depth--;
		}
	}

	if (depth > 0) ALERT(at_warning, "COM_LoadMaterials: %s: EOF reached without closing brace\n", path);
	if (depth < 0) ALERT(at_warning, "COM_LoadMaterials: %s: EOF reached without opening brace\n", path);

	matlist = (matdesc_t *)Mem_Alloc(sizeof(matdesc_t) * matcount);
	memcpy(matlist, oldmaterials, oldcount * sizeof(matdesc_t));
	Mem_Free(oldmaterials);
	pfile = afile; // start real parsing

	int current = oldcount; // starts from

	while (pfile != NULL)
	{
		pfile = COM_ParseFile(pfile, token);
		if (!pfile) break;

		if (current >= matcount)
		{
			ALERT(at_error, "COM_LoadMaterials: material parse is overrun %d > %d\n", current, matcount);
			break;
		}

		matdesc_t *mat = &matlist[current];

		// read the material name
		Q_strncpy(mat->name, token, sizeof(mat->name));
		COM_StripExtension(mat->name);
		mat->hash = COM_GetMaterialHash(mat);

		if (!com_matnames.emplace(COM_MaterialKey(mat->name), current).second)
			ALERT(at_warning, "COM_LoadMaterials: material %s was duplicated, the first definition is used\n", mat->name);
		com_mathashes.emplace(mat->hash, current);

		// set defaults
		mat->detailScale[0] = 10.0f;
		mat->detailScale[1] = 10.0f;
		mat->smoothness = DEFAULT_SMOOTHNESS;

		// read opening brace
		pfile = COM_ParseFile(pfile, token);
		if (!pfile) break;

		if (token[0] != '{')
		{
			ALERT(at_error, "COM_LoadMaterials: found %s when expecting {\n", token);
			break;
		}

		while (pfile != NULL)
		{
			pfile = COM_ParseFile(pfile, token);
			if (!pfile)
			{
				ALERT(at_error, "COM_LoadMaterials: EOF without closing brace\n");
				goto getout;
			}

			// description end goto next material
			if (token[0] == '}')
			{
				current++;
				break;
			}
			else if (!Q_stricmp(token, "glossExp")) // for backward compatibility
			{
				pfile = COM_ParseFile(pfile, token);
				if (!pfile)
				{
					ALERT(at_error, "COM_LoadMaterials: hit EOF while parsing 'glossExp'\n");
					goto getout;
				}

				flValue = Q_atof(token);
				flValue = bound(0.0f, flValue, 256.0f);
				mat->smoothness = sqrt(flValue / 256.0f);
			}
			else if (!Q_stricmp(token, "smoothness"))
			{
				pfile = COM_ParseFile(pfile, token);
				if (!pfile)
				{
					ALERT(at_error, "COM_LoadMaterials: hit EOF while parsing 'smoothness'\n");
					goto getout;
				}

				mat->smoothness = Q_atof(token);
				mat->smoothness = bound(0.0f, mat->smoothness, 1.0f);
			}
			else if (!Q_stricmp(token, "detailScale"))
			{
				pfile = COM_ParseFile(pfile, token);
				if (!pfile)
				{
					ALERT(at_error, "COM_LoadMaterials: hit EOF while parsing 'detailScale'\n");
					goto getout;
				}

				mat->detailScale = Q_atov2(token);
				mat->detailScale[0] = bound(0.01f, mat->detailScale[0], 100.0f);
				mat->detailScale[1] = bound(0.01f, mat->detailScale[1], 100.0f);
			}
			else if (!Q_stricmp(token, "detailmap"))
			{
				pfile = COM_ParseFile(pfile, token);
				if (!pfile)
				{
					ALERT(at_error, "COM_LoadMaterials: hit EOF while parsing 'detailmap'\n");
					goto getout;
				}

				COM_FixSlashes(token);
				Q_strncpy(mat->detailmap, token, sizeof(mat->detailmap));
			}
			else if (!Q_stricmp(token, "diffuseMap"))
			{
				pfile = COM_ParseFile(pfile, token);
				if (!pfile)
				{
					ALERT(at_error, "COM_LoadMaterials: hit EOF while parsing 'diffusemap'\n");
					goto getout;
				}

				COM_FixSlashes(token);
				Q_strncpy(mat->diffusemap, token, sizeof(mat->diffusemap));
			}
			else if (!Q_stricmp(token, "normalMap"))
			{
				pfile = COM_ParseFile(pfile, token);
				if (!pfile)
				{
					ALERT(at_error, "COM_LoadMaterials: hit EOF while parsing 'normalmap'\n");
					goto getout;
				}

				COM_FixSlashes(token);
				Q_strncpy(mat->normalmap, token, sizeof(mat->normalmap));
			}
			else if (!Q_stricmp(token, "glossMap"))
			{
				pfile = COM_ParseFile(pfile, token);
				if (!pfile)
				{
					ALERT(at_error, "COM_LoadMaterials: hit EOF while parsing 'glossmap'\n");
					goto getout;
				}

				COM_FixSlashes(token);
				Q_strncpy(mat->glossmap, token, sizeof(mat->glossmap));
			}
			else if (!Q_stricmp(token, "AberrationScale"))
			{
				pfile = COM_ParseFile(pfile, token);
				if (!pfile)
				{
					ALERT(at_error, "COM_LoadMaterials: hit EOF while parsing 'AberrationScale'\n");
					goto getout;
				}

				mat->aberrationScale = Q_atof(token) * 0.1f;
				mat->aberrationScale = bound(0.0f, mat->aberrationScale, 0.1f);
			}
			else if (!Q_stricmp(token, "ReflectScale"))
			{
				pfile = COM_ParseFile(pfile, token);
				if (!pfile)
				{
					ALERT(at_error, "COM_LoadMaterials: hit EOF while parsing 'ReflectScale'\n");
					goto getout;
				}

				mat->reflectScale = Q_atof(token);
				mat->reflectScale = bound(0.0f, mat->reflectScale, 1.0f);
			}
			else if (!Q_stricmp(token, "RefractScale"))
			{
				pfile = COM_ParseFile(pfile, token);
				if (!pfile)
				{
					ALERT(at_error, "COM_LoadMaterials: hit EOF while parsing 'RefractScale'\n");
					goto getout;
				}

				mat->refractScale = Q_atof(token);
				mat->refractScale = bound(0.0f, mat->refractScale, 1.0f);
			}
			else if (!Q_stricmp(token, "SwayHeight"))
			{
				pfile = COM_ParseFile(pfile, token);
				if (!pfile)
				{
					ALERT(at_error, "COM_LoadMaterials: hit EOF while parsing 'SwayHeight'\n");
					goto getout;
				}

				mat->swayHeight = Q_atoi(token);
			}
			else if (!Q_stricmp(token, "ReliefScale"))
			{
				pfile = COM_ParseFile(pfile, token);
				if (!pfile)
				{
					ALERT(at_error, "COM_LoadMaterials: hit EOF while parsing 'ReliefScale'\n");
					goto getout;
				}

				mat->reliefScale = Q_atof(token);
				mat->reliefScale = bound(0.0f, mat->reliefScale, 1.0f);
			}
			else if (!Q_stricmp(token, "material"))
			{
				pfile = COM_ParseFile(pfile, token);
				if (!pfile)
				{
					ALERT(at_error, "COM_LoadMaterials: hit EOF while parsing 'material'\n");
					goto getout;
				}

				mat->effects = COM_FindMatdef(token);
			}
			else ALERT(at_warning, "COM_LoadMaterials: unknown material token %s\n", token);
		}

		// apply default values
		if (!mat->effects)
			mat->effects = COM_MatdefForTexture(mat->name);
	}
getout:

#ifdef CLIENT_DLL
	gEngfuncs.COM_FreeFile(afile);
#else
	FREE_FILE(afile);
#endif
	ALERT(at_aiconsole, "COM_LoadMaterials: %d materials parsed\n", current);
}

matdesc_t *COM_FindMaterial(const char *texName)
{
	const auto entry = com_matnames.find(COM_MaterialKey(texName));
	if (entry != com_matnames.end())
		return &(*g_matDescList)[entry->second];

	const int type = COM_TextureType(texName);
	return type >= 0 ? &com_typedesc[type] : COM_DefaultMatdesc();
}

matdesc_t *COM_FindMaterial(uint32_t matHash)
{
	const auto entry = com_mathashes.find(matHash);
	return entry != com_mathashes.end() ? &(*g_matDescList)[entry->second] : COM_DefaultMatdesc();
}

void COM_InitMaterials(matdesc_t *&matlist, int &matcount)
{
	int count = 0;
#ifdef CLIENT_DLL
	char **filenames = FS_SEARCH("scripts/*.mat", &count, 0);
#else
	char **filenames = GET_FILES_LIST("scripts/*.mat", &count, 0);
#endif

	g_matDescList = &matlist;
	g_matDescCount = &matcount;

	// sequentially load materials
	matcount = 0;
	com_matnames.clear();
	com_mathashes.clear();
	for (int i = 0; i < count; i++) {
		COM_LoadMaterials(filenames[i]);
	}
}

uint32_t COM_GetMaterialHash(matdesc_t *mat)
{
	if (mat)
	{
		uint32_t hash;
		CRC32_Init(&hash);
		CRC32_ProcessBuffer(&hash, mat->name, strlen(mat->name));
		hash = CRC32_Final(hash);
		return hash;
	}
	return 0;
}
