# Phase 0 – Bestandsaufnahme Kartenformat und Laufzeit

Stand: 22. Dezember 2026. Diese Datei ist das Ergebnis von Phase 0 aus
`plans/bsp-next.md`. Sie beschreibt den tatsächlichen Stand des Checkouts, nicht
das Zielformat. Alle Aussagen wurden aus Quellcode, Build-Konfiguration und
ausgeführten Builds/Tests belegt; lokale, nicht committete Änderungen sind
ausdrücklich als solche markiert.

## 1. Geprüfter Stand

| Repository | Revision | Zustand |
| --- | --- | --- |
| PrimeXT-GM (Root) | `a9ce52707b2a176d0dfb100f5580d139bbac7556`, Branch `render-hdr-lighting` | Arbeitsbaum schmutzig (`git status --porcelain`: 252 Einträge; u. a. `AGENTS.md`/`plans/` lokal, frühere Tracy-/PAK-/Doku-Arbeiten). `build_info_gen.h` meldet `a9ce527-dirty`. |
| Xash3D FWGS Fork (`xash3d/`) | `b45780d051e1297769d6ad6be8373e112c5ea96a` (`continuous-2-gb45780d0`) | Schmutzig: `engine/common/mod_sprite.c`, `engine/sprite.h`, `filesystem/filesystem_internal.h`, `filesystem/searchpath.c`, `filesystem/tests/no-init.c` geändert; `filesystem/pxpak.c` untracked. |
| HLAM (`utils/hlam/`) | `3e0bd476e2400d08282f25c0b007267b5ca1cbd1` | Schmutzig (PAK-Mounting-/Studio-Arbeiten aus vorheriger Arbeit). |
| HammerTime (`utils/hammertime/`) | `07ab695fc6dcfcfa459a874716fee8cbcd151fdd`, Branch `master` | Schmutzig: 20 geänderte Dateien, `HammerTime.Desktop/`, `global.json`, `Directory.Build.props`, `.github/workflows/dotnet-build-linux.yml` untracked. |
| XashMS (`xash3d/masterserver/`) | `ab1de0041c374729fcbbf822e5f94ea1bcfebf3a` | Submodul, für das Kartenformat nicht relevant. |
| Tracy (`external/tracy/`) | `87924acdd99f97a58e08ef7cd0c17a7f8543caa1` (v0.12.0) | Submodul. |
| vcpkg (`external/vcpkg/`) | `9e593bb18ea69cc5095e012465dcd675a822ed0d` (2026.07.29) | Submodul; Manifest-Baseline in `vcpkg.json` ist `962e5e39f8a25f42522f51fffc574e05a3efd26b`. |

Werkzeuge der Prüfung: `g++ 13.3.0`, CMake 3.28.3, Ninja 1.11.1, Python 3.14.9,
`dotnet 10.0.116` innerhalb `utils/hammertime/` (global `dotnet --version` meldet
11.0.101; `global.json` pinnt `10.0.100`, `rollForward: latestMinor`), waf 2.1.9.
Die Builds sind inkrementell auf dem vorhandenen Stand verifiziert; es wurde kein
vollständiger Clean-Rebuild aller Projekte durchgeführt.

## 2. Kurzfazit für die Formatentscheidung

1. **BSP v30 ist der zentrale Vertrag, nicht nur ein Dateiformat.** Engine-Loader,
   PrimeXT-Client-Renderer und PrimeXT-Server lesen dieselbe BSP-Datei jeweils
   erneut und bauen daraus getrennte In-Memory-Modelle. Ein neues Format braucht
   deshalb entweder einen gemeinsamen versionierten In-Memory-Loader oder
   mindestens klar getrennte, validierte Konvertierungspfade für Engine,
   Renderer und Server.
2. **Es gibt keine Zellen, stabile IDs oder Streaming-Grenzen.** Die Welt ist ein
   einziger BSP-Baum (`model_t`), der vollständig geladen, in GPU-Puffer kopiert
   und im Server in einen PhysX-Triangle-Mesh gebacken wird.
3. **Die Limitdefinitionen sind doppelt vorhanden und weichen ab.**
   `xash3d/common/bspfile.h` hat einen `XASH_ENGINE`-Zweig (größere Limits) und
   einen PrimeXT/Tools-Zweig (kleinere, BSP30-kompatible Limits). Engine und
   PrimeXT-Tools/Client/Server können daher unterschiedliche Obergrenzen für
   dasselbe Format sehen.
4. **32-Bit ist tief im ABI verankert.** Insbesondere `mnode_t` komprimiert auf
   32-Bit-Zeigern, 16-Bit-Clipnodes, `sv_game.c`-Stringpool-Sonderpfade,
   `pm_defs.h` und Build-/CI-Matrizen. Eine 64-Bit-Only-Entscheidung ist vor dem
   Format-Freeze sauber zu isolieren.
5. **PrimeXT besitzt einen eigenen Welt-Renderer** in `client/render/`, der die
   BSP-Rohdaten nach dem Engine-Loader ein zweites Mal parst und daraus
   Renderdaten, Materialien, Licht- und HDR-Erweiterungen aufbaut. Der
   Engine-Loader bleibt die Quelle für Kollision, Entities und Netzwerk.
6. **Kollision ist zweigleisig.** Der Standardpfad nutzt BSP-Clipnodes; PrimeXT
   überschreibt auf dem Server Teile davon über `physics_interface_t` mit PhysX
   (Triangle Mesh aus `model_t`, Cache `cache/maps/<map>.bin`). Beide Pfade
   müssen bei einem neuen Format dieselbe Geometrie und dieselben
   Content-/Hull-Informationen erhalten.
7. **Die Map-Compiler sind BSP30-spezifisch.** `pxcsg`, `pxbsp`, `pxvis`, `pxrad`
   teilen sich globale `d*`-Arrays und schreiben/lesen ausschließlich BSP v30 mit
   XASH-Extra-Header v4. Es gibt keinen Format-Schalter und keine Zellstruktur.
8. **HammerTime ist als Editor wiederverwendbar, aber noch nicht
   plattformneutral.** Die Format-/Provider-/Command-Schicht ist brauchbar; die
   WinForms-Oberfläche, D3D11/SharpDX-Pfade und einige Prozess-Helfer sind
   Windows-spezifisch. Ein eigenständiges Submodul mit klarer 64-Bit- und
   Linux-Policy ist die risikoärmste Integrationsform (Details siehe
   `docs/editor-integration/hammertime-audit.md`).

## 3. Architekturüberblick (Ist-Zustand)

```text
.map (Worldcraft/Hammer/Radiant/QuArK)
        │
        ▼
 pxcsg ──► .bsp/.prt (BSP30 + XASH v4; Geometrie, Brush-Entities, Hulls)
        │
        ▼
 pxbsp ──► BSP30 (BSP-Baum, Faces, Leafs, Clipnodes, VIS-Platzhalter)
        │
        ▼
 pxvis ──► PVS/PHS in BSP30; erhält XASH-Extension/PXED
        │
        ▼
 pxrad ──► Lighting, Deluxemaps, Worldlights, Ambient Cubes, VLIT, PXED (HLMP/HPRB/HVLT)
        │
        ▼
 maps/<name>.bsp
        │
        ├──► Engine: xash3d/engine/common/mod_bmodel.c
        │      Mod_LoadBrushModel → model_t (plane/vertex/node/leaf/surface/clipnode/textures/entities)
        │      ├── Server: sv_world/sv_phys (BSP-Hull-Tracing) + PrimeXT server/physx (PhysX-Mesh)
        │      └── Client: cl_* Entities/Networking
        │
        ├──► PrimeXT Client-Renderer: client/render/gl_world_new.cpp:Mod_LoadWorld
        │      parst Roh-BSP + XASH-Extra-Header + PXED erneut
        │      → gl_world_t, msurface/mextrasurf, Materialien, Lichter, HDR-Daten,
        │        VBO/IBO, Draw-Listen
        │
        └──► PrimeXT Server-Materialpfad: server/sv_materials.cpp:Mod_LoadWorld
               → sv_materials, Landscapes, Material->texture-Verknüpfung
```

Der Engine-Loader ruft nach dem Laden `ref.dllFuncs.Mod_ProcessRenderData` auf
(`xash3d/engine/common/model.c`, `Mod_LoadModel`), was in
`xash3d/ref/gl/gl_context.c:128` `Mod_ProcessRenderData` erreicht. Diese Funktion
ruft `gEngfuncs.drawFuncs->Mod_ProcessUserData` auf; das ist der Pointer auf
`HUD_ProcessModelData` aus `client/cdll_int.cpp`/`client/render/gl_rmain.cpp`
(`HUD_GetRenderInterface`, `gl_rmain.cpp:1177`). Für die Welt landet das in
`R_ProcessWorldData` (`client/render/gl_world_new.cpp:2264`) und
`Mod_LoadWorld` (`:2002`). Auf dem dedizierten Server ruft der Engine-Loader
stattdessen `svgame.physFuncs.Mod_ProcessUserData` auf; PrimeXT registriert
`SV_ProcessModelData` (`server/physic.cpp:283`), das für `MODEL_WORLD`
`SV_ProcessWorldData` (`server/sv_materials.cpp:420`) ausführt.

## 4. Erkennung, Versionen und Lump-Validierung

### 4.1 Dateierkennung im Engine-Loader

`Mod_LoadModel` (`xash3d/engine/common/model.c:299`) liest die Datei vollständig
in den Speicher und verzweigt über die ersten vier Bytes:

| Signatur | Konstante | Loader | Quelle |
| --- | --- | --- | --- |
| `IDST` | `IDSTUDIOHEADER` | Studio-Modell | `model.c:344-357` |
| `IDSP` | `IDSPRITEHEADER` | Sprite | `model.c` |
| `IDPO` | `IDALIASHEADER` | Quake-Aliasmodell | `model.c` |
| `29` (LE) | `Q1BSP_VERSION` | `Mod_LoadBrushModel` | `model.c:355-359`, `bspfile.h:33` |
| `30` (LE) | `HLBSP_VERSION` | `Mod_LoadBrushModel` | `model.c:356-359`, `bspfile.h:34` |
| `BSP2` (4CC) | `QBSP2_VERSION` | `Mod_LoadBrushModel` | `model.c:358`, `bspfile.h:34` |

`P2BSP_VERSION` (`32`) ist in `xash3d/common/bspfile.h:375` definiert, wird aber
im Engine-Loader nicht verwendet. Die tatsächlich unterstützte erweiterte
32-Bit-Variante ist `QBSP2_VERSION` (BSP2 mit `dnode32_t`, `dleaf32_t`,
`dface32_t`, `dedge32_t`, `dclipnode32_t`); `MODEL_QBSP2` wird in
`Mod_LoadBmodelLumps` (`mod_bmodel.c:4218-4220`) gesetzt.

### 4.2 Header, XASH-Extra-Header, BSPX

- Standard-BSP: `dheader_t` mit `version` und 15 `dlump_t`
  (`bspfile.h:157-170`). Die Lump-Reihenfolge ist Quake/Half-Life-kompatibel
  (`LUMP_ENTITIES=0` bis `LUMP_MODELS=14`, `HEADER_LUMPS=15`, `bspfile.h:136-155`).
- XASH-Extra-Header: direkt nach `dheader_t` folgt `dextrahdr_t` mit `id =
  IDEXTRAHEADER` ("XASH" little endian), `version = 4` und 12 `dlump_t`
  (`bspfile.h:38-42`, `:157-170`; PrimeXT-Sicht `:378-385`, `:458-466`).
  `EXTRA_VERSION_OLD = 2` wird im Client-Renderer für P2:Savior-Altbestand
  akzeptiert (`client/render/gl_world_new.cpp:2085-2091`).
- BSPX: `Mod_FindEndOfBSPFile` sucht das tatsächliche Dateiende über alle
  Standard- und XASH-Extra-Lumps; `Mod_FindBSPX` (`mod_bmodel.c:4154`) prüft
  anschließend an einem 4-Byte-aligneten Offset auf `IDBSPXHEADER` ("BSPX").
  Der Engine-Loader unterstützt BSPX-Lumps für `RGBLIGHTING` und `LIGHTINGDIR`
  (`bspxlumps`, `mod_bmodel.c:546-564`). **Der PrimeXT-Client-Renderer
  (`Mod_LoadWorld`) und der Server-Materialpfad parsen BSPX nicht**; sie lesen
  nur Standard- und XASH-Extra-Lumps.

### 4.3 Validierung im Engine-Loader

`Mod_SwapBSPLumps` (`mod_bmodel.c`) tauscht Header und Extra-Header auf
Big-Endian-Systemen. `Mod_LoadBmodelLumps` (`mod_bmodel.c:4185`) setzt danach
Flags (u. a. BSP30EXT, Blue-Shift-Lump-Tausch) und lädt Lumps über die
generische Tabelle `srclumps`/`extlumps`/`bspxlumps` mit `Mod_LoadLump`
(`mod_bmodel.c:759`). Geprüft werden:

- `filelen` durch `entrysize` teilbar, Mindestanzahl `mincount`, Höchstanzahl
  `maxcount`; `CHECK_OVERFLOW` markiert kritische Lumps (Nodes, Texinfo, Faces,
  Leafs) als Fehler, andere nur als Warnung (`Mod_LoadLump`, `mod_bmodel.c:850-880`).
- Lump-Größen/Indizes werden an vielen Stellen **nicht** zentral gegen die
  Dateilänge geprüft, bevor der Pointer in den Rohpuffer gesetzt wird
  (`(byte *)in + l.fileofs` in `Mod_LoadLump`). Das ist ein Risiko für das neue
  Format; eine zentrale Bereichsvalidierung ist Pflicht.
- Clipnodes: 16-Bit- und 32-Bit-Erkennung anhand BSP-Version und
  Größen-/Anzahlheuristik (`Mod_LoadLump`, `:815-845`; `CopyLumpClipnodes` in den
  Tools analog). Rekursive Zählung/Remapping prüft
  `MAX_MAP_CLIPNODES_HLBSP` (32767) bzw. `MAX_MAP_CLIPNODES_BSP2` (524288)
  (`mod_bmodel.c:1818-1875`, `Mod_LoadClipnodes` ab `:3820`).
- Nodes/Leafs: `Mod_LoadNodes` prüft bei 32-Bit-Nodes die 24-Bit-Face-Indizes nur
  in `!XASH_64BIT`; im 64-Bit-Build werden sie in zwei 16-Bit-Felder aufgeteilt
  (`mod_bmodel.c:3497-3545`). `Mod_LoadMarkSurfaces` prüft Surface-Indizes gegen
  `numsurfaces`, repariert aber bei kleinen Maps negative 16-Bit-Werte
  (`mod_bmodel.c:2574-2613`).
- Entities werden nicht als JSON, sondern als tokenisierter Key-Value-Text
  geladen (`Mod_LoadEntities`, `mod_bmodel.c:2335`; `Mod_FindModelOrigin` liest
  sie erneut für Brush-Origins).
- `Mod_TestBmodelLumps` (`mod_bmodel.c:4361`) prüft Lumps für Dateien mit
  BSP30EXT und erkennt Blue-Shift-vertauschte Entities/Planes; BSPX wird dort
  noch nicht getestet (`// FIXME: BSPX testing`, `:4428`).

### 4.4 PXED-Container

PrimeXT nutzt XASH-Extra-Lump 6 (`LUMP_EXTDATA_PRIMEXT`, früher
`LUMP_COLLISION`) als versionierten `PXED`-Container
(`common/bsp_extdata.h`; `plans/docs/hdr-lightmaps.md`). Header 24 Bytes,
Directory-Einträge 24 Bytes, 4-Byte-Alignment, nicht überlappende Bereiche,
signed-32-Bit-Gesamtgröße. `BspExtData::Parse` (`bsp_extdata.h:83`) validiert
Magic, Version, Größen, Offsets, Flags und Bereichsgrenzen;
`BspExtData::Serialize` (`:110`) prüft Int32-Grenzen. Die Tools laden den Lump
in `g_primextdata`, bearbeiten bekannte Chunks über `SetPrimeXTChunk`
(`utils/common/bspfile.cpp:40`) und schreiben ihn beim BSP-Write zurück
(`WriteBSPFile`, `utils/common/bspfile.cpp`). Unbekannte Chunks werden beim
Bearbeiten eines bekannten Chunks nur dann erhalten, wenn `Parse` den gesamten
Container akzeptiert; bei unbekannter/fehlerhafter Container-Version bricht
`SetPrimeXTChunk` mit `COM_FatalError` ab.

Die vorhandenen Chunks sind `HLMP` (v1/v2, RGB16F-Lightmaps mit Decode-Scale),
`HPRB` (v1, SH9-Probes) und `HVLT` (v1, HDR-Vertexlicht). Der Client-Renderer
liest sie in `Mod_LoadWorld` (`client/render/gl_world_new.cpp:2071-2083`) und
`Mod_LoadHdrLightmaps` (`client/render/gl_lightmap_hdr.cpp:186`); ungültige
Chunks führen zum LDR-Fallback.

### 4.5 Namenskollision des Arbeitsnamens `BSPX2`

Der Arbeitsname `BSPX2` ist **keine freie Kennung** und darf nicht als
endgültiger Formatname oder Magic verwendet werden:

- `BSPX` ist bereits ein etablierter Erweiterungscontainer für Quake-/BSP-
  Dateien: Magic `"BSPX"` (`IDBSPXHEADER`, `xash3d/common/bspfile.h:41`),
  4-Byte-ausgerichtetes Verzeichnis mit 24-Byte-Namen und `fileofs`/`filelen`.
  Die Xash3D-Engine implementiert ihn in `Mod_FindBSPX`
  (`mod_bmodel.c:4154`) und lädt daraus u. a. `RGBLIGHTING`/`LIGHTINGDIR`.
  Die verbreitete BSPX-Spezifikation (FTEQW/ezQuake/QuakeSpasm) beschreibt
  BSPX ebenfalls als Container für zusätzliche, optionale Lumps zu einem
  bestehenden BSP (nicht als eigenständiges Kartenformat)
  (`http://svn.code.sf.net/p/fteqw/code/trunk/specs/bspx.txt`;
  `https://quakewiki.org/wiki/Quake_BSP_Format`).
- `BSP2` ist bereits das 4-Byte-Magic `BSP2` (`QBSP2_VERSION`, Version 28/29-
  Nachfolger mit 32-Bit-Strukturen); Xash3D erkennt es in `model.c:358` und
  beschreibt es in `con_utils.c:151-152` als „Darkplaces BSP2“. `P2BSP_VERSION`
  (32) ist die historische P2:Savior-Variante. Ein Name `BSPX2` wird daher
  entweder als „BSPX Version 2“ oder als „BSP2 mit BSPX“ missverstanden und
  kollidiert semantisch mit beiden bestehenden Kennungen.
- Eine lokale Suche im Checkout findet keinen Verwender von `BSPX2`; die
  Ableitung aus zwei existierenden Formaten bleibt aber eine
  Verwechslungsgefahr für Loader, Tools, Dateiendungen und Dokumentation.

**Empfehlung:** `BSPX2` bleibt ausschließlich Arbeitstitel in Planungsdokumenten.
Phase 1 muss eine eigenständige, kurze Magic (4 Byte bzw. 8 Byte) und
Dateiendung vorschlagen, die nicht mit `BSP2`, `2PSB`, `BSPX`, `HLBSP` oder
`IBSP` beginnt bzw. verwechselt werden kann; die endgültige Festlegung erfolgt
nach Prüfung gegen die BSPX-/BSP2-Spezifikationen und einer Magic-Kollisionssuche
im Quellbaum.

## 5. Datenmodell

### 5.1 On-Disk (BSP30)

Die Datei besteht aus 15 Standard-Lumps plus optionalem XASH-Extra-Header und
optionalem BSPX-Verzeichnis. Wichtige Strukturen in `xash3d/common/bspfile.h`:

| Struktur | Inhalt | Relevante Felder |
| --- | --- | --- |
| `dmodel_t` | Embedded Submodell (Welt = Modell 0) | `mins/maxs/origin`, `headnode[4]`, `visleafs`, `firstface/numfaces` |
| `dplane_t` | Flugzeug | `normal[3]`, `dist`, `type` |
| `dvertex_t` | Eckpunkt | `point[3]` (float) |
| `dnode_t` / `dnode32_t` | BSP-Knoten | `planenum`, `children[2]`, Bounds, Face-Bereich |
| `dleaf_t` / `dleaf32_t` | BSP-Blatt | `contents`, `visofs`, Bounds, `firstmarksurface/nummarksurfaces`, `ambient_level[4]` |
| `dface_t` / `dface32_t` | Polygonfläche | `planenum`, `side`, `firstedge/numedges`, `texinfo`, `styles[4]`, `lightofs` |
| `dedge_t` / `dedge32_t` | Kante | `v[2]` (16/32 Bit) |
| `dsurfedge_t` | Surfedge | `int32_t`, Vorzeichen = Kantenrichtung |
| `dmarkface_t` / `dmarkface32_t` | Marksurface | 16/32 Bit Index |
| `dtexinfo_t` | Texturkoordinaten | `vecs[2][4]`, `miptex`, `flags`, `faceinfo` |
| `dclipnode_t` / `dclipnode32_t` | Kollisions-Hull | `planenum`, `children[2]` (16/32 Bit) |
| `dmiptexlump_t` / `miptex_t` | Eingebettete Texturen | Mipmaps, Name, Größe |
| `dworldlight_t` | Weltlicht | Emittyp, Style, Intensität, Normale, Radius, Leaf, Face, Modell |

Zusätzliche XASH-Lumps: `LUMP_LIGHTVECS` (Deluxemap), `LUMP_FACEINFO`,
`LUMP_CUBEMAPS`, `LUMP_VERTNORMALS`, `LUMP_LEAF_LIGHTING`,
`LUMP_WORLDLIGHTS`, `LUMP_EXTDATA_PRIMEXT` (`PXED`), `LUMP_AINODEGRAPH`,
`LUMP_SHADOWMAP`, `LUMP_VERTEX_LIGHT`, `LUMP_VISLIGHTDATA`,
`LUMP_SURFACE_LIGHT` (`bspfile.h:110-133` Engine-Sicht; `:453-466`
PrimeXT-Sicht).

### 5.2 Engine-In-Memory (`model_t`)

`xash3d/common/com_model.h` definiert `model_t` (`:1027-1111` in der
PrimeXT-Sicht) mit Zeigern auf `submodels`, `planes`, `leafs`, `vertexes`,
`edges16`/`edges32`, `nodes`, `texinfo`, `surfaces`, `surfedges`,
`clipnodes16`/`clipnodes32`, `marksurfaces`, `hulls[4]`, `textures`,
`visdata`, `lightdata`, `entities`. Wichtige Laufzeitstrukturen:

- `mnode_t`/`mleaf_t` (`com_model.h:830-885`): gemeinsame Felder `contents`,
  `visframe`, `minmaxs[6]`, `parent`; Leafs zusätzlich `compressed_vis`,
  `efrags`, `firstmarksurface`, `nummarksurfaces`, `cluster`,
  `ambient_sound_level[4]`.
- `msurface_t` (`:975-1007`): `plane`, `flags`, `firstedge/numedges`,
  `texturemins/extents` (short), `polys`, `texinfo`, `styles[4]`,
  `lightmaptexturenum`, `samples`, `info` (`mextrasurf_t`).
- `mextrasurf_t` (`:889-973`): Deluxemap-/Shadow-Pointer, Lightmap-Koordinaten,
  Licht-Array `lights[8]`, Grass, Shader-Caches, Reserven.
- `model_t` ist gleichzeitig Engine-Modell für Collision und Client-Modell;
  der Server sieht dieselben Strukturen über die Game-DLL-Schnittstelle.

`com_model.h` enthält explizite 32/64-Bit-Abhängigkeiten:
`STATIC_CHECK_SIZEOF(mnode_t, 52, 72)` und weitere Größenprüfungen
(`com_model.h` bei `:585`), `#if !XASH_64BIT`-komprimierte Kinder in `mnode_t`
(`:157-180`), unterschiedliche `texture_t`-Reserven (`:771`) und
`mextrasurf_t`-Reserven (`:968-973`), sowie `node_child`/`node_children` mit
Sonderpfad für 32-Bit-`MODEL_QBSP2` (`:597-620`).

### 5.3 PrimeXT-Renderer-Welt

`client/render/gl_world.h` definiert `gl_world_t` (u. a. `features`, `leafs`
vom Typ `mextraleaf_t`, `materials`, `leaflights`, `worldlights`, Normals,
Cubemaps, HDR-Probe-/Vertexlicht-Felder, VBO-/Draw-Daten). Die Welt wird in
`client/render/gl_world_new.cpp` aus dem Roh-BSP und `model_t` aufgebaut:

- `Mod_LoadWorld` (`:2002`) prüft Feature-Parmer der Engine, ruft
  `Mod_SetupLeafExtradata`, lädt Landscapes (`R_LoadLandscapes`), Materialien
  (`Mod_LoadWorldMaterials`), markiert Submodell-Faces, erkennt Sky/Mirror/
  Portal/Monitor/Movie-Flächen, lädt Cubemaps/Worldlights/Vertexlighting/
  Surfacelighting/VisLightData und `PXED`-HDR (`Mod_LoadHdrLightmaps`), ruft
  `Mod_FinalizeWorld`, `Mod_CreateBufferObject`, Cinematics, Default-Lights,
  Grass und `Mod_PrecacheShaders` auf.
- `R_MarkWorldVisibleFaces` (`client/render/gl_rmain.cpp:273`) erzeugt pro Frame
  die sichtbare Flächenmenge aus PVS-Bits, Leaf-Bounds, Frustum-Cull und
  optionalem Overview-Cull; `R_SetupViewCache` (`gl_rmain.cpp:360ff`) erstellt
  anschließend Draw-Listen und ruft `R_CullSurface`.
- Der Client-Renderer besitzt eigenen `worldmodel`-Pointer (`gl_rmain.cpp:38`)
  und arbeitet auf den gleichen `msurface_t`/`mextrasurf_t`-Arrays, die der
  Engine-Loader allokiert hat, ergänzt sie aber um renderer-spezifische Daten.

### 5.4 Server-Material-/Landscape-Welt

`server/sv_materials.cpp:366` (`Mod_LoadWorld`) liest das Roh-BSP erneut, lädt
`maps/<map>_land.txt` über `SV_LoadLandscapes`, alloziert `sv_materials` in
Größe `mod->numtextures`, verknüpft `texture_t::material` mit Materialbeschreibungen
(`SV_FindMaterial`, `Mod_CopyMaterialDesc`) und verarbeitet Landscapes pro
Surface (`Mod_ProcessLandscapes`). Dieser Pfad ist unabhängig vom Client-Pfad,
nutzt aber dieselben `model_t`-Texturen und -Surfaces.

## 6. Renderer-Pfad

- `client/render/` wird als statische Bibliothek `renderer` gebaut und in den
  Client gelinkt (`client/render/CMakeLists.txt`). Der Client exportiert
  `HUD_GetRenderInterface` (`client/cdll_int.cpp:499`,
  `client/render/gl_rmain.cpp:1177`), füllt `render_interface_t` und erhält
  `render_api_t` von der Engine.
- Der Engine-Renderer `xash3d/ref/gl/ref_gl.so` bleibt geladen; PrimeXT prüft in
  `HUD_GetRenderInterface`, dass `r_refdll` nicht `soft` ist
  (`client/render/gl_rmain.cpp:1201-1217`). Der Engine-Ref-Pfad ruft
  `Mod_ProcessRenderData` (`xash3d/ref/gl/gl_context.c:128`) und überlässt
  PrimeXT die Welt-/Studio-Verarbeitung über `drawFuncs->Mod_ProcessUserData`.
- Die Engine lädt und hält `model_t`, Texturen, Entities, Kollisionsdaten und
  Netzwerkdaten. PrimeXT verarbeitet Weltgeometrie in eigene GPU-Puffer:
  `Mod_CreateBufferObject` (`client/render/gl_world_new.cpp:1796`), Vertex-/
  Indexlisten, Materialien, Licht-/Schattenpfade.
- Der Renderer unterstützt klassische LDR-Lightmaps und Deluxemaps sowie die
  PXED-HDR-Pfade (`gl_hdr`): RGB16F-Lightmaps (`HLMP`), SH9-Probes (`HPRB`)
  und FP32-Vertexlicht (`HVLT`). Die Details stehen in
  `plans/docs/hdr-lightmaps.md`, `plans/docs/hdr-probes.md` und
  `plans/docs/hdr-vertex-lighting.md` sowie in
  `documentation/docs/eng/supported_formats.md`.
- Renderer-Limits (Auszug): `MAX_LIGHTMAPS = 256`, `MAX_DLIGHTS = 64`,
  `MAX_SHADOWMAPS = NUM_SHADOW_SPLITS + 1`, `MAX_SORTED_FACES = 32768`,
  `MAX_MAP_ELEMS = MAX_MAP_VERTS * 5`, `MAX_PARTICLES = 8192`,
  `MAX_LANDSCAPE_LAYERS = 16` (`client/render/gl_local.h:45-56`,
  `gl_world.h:37`, `gl_rpart.h:23`, `common/com_model.h`).

## 7. Sichtbarkeit und Culling

1. **PVS:** Der Engine-Loader komprimiert PVS-Daten aus dem BSP
   (`Mod_DecompressPVS`, `Mod_CompressPVS`, `Mod_FatPVS`,
   `Mod_GetPVSForPoint`, `mod_bmodel.c:1051-1240`). Leafs tragen `cluster`;
   `IsLiquidContents`/Ambient-Level sind separate Leaf-Felder.
2. **Client-Frame:** `R_SetupViewCache` berechnet `ENGINE_SET_PVS` mit
   `R_GetPVSRadius()` (Default 2.0) und schreibt `RI->view.pvsarray`
   (`gl_rmain.cpp:439-457`). `R_MarkWorldVisibleFaces` iteriert alle Leafs mit
   gesetztem PVS-Bit und markiert deren Marksurfaces in `visfaces`
   (`gl_rmain.cpp:273-345`).
3. **Frustum-/Top-View-Culling:** pro Leaf mit
   `frustum.CullBoxFast(eleaf->mins, eleaf->maxs)`, optional
   `R_CullNodeTopView`; pro Surface `R_CullSurface`
   (`gl_rmain.cpp:508-690`, `R_SetupViewCache`). Submodelle laufen über
   `R_MarkSubmodelVisibleFaces` (`gl_world_new.cpp:2297`).
4. **Occlusion:** `client/render/gl_occlusion.*`/`SURF_OCCLUDED`,
   `SURF_QUEUED`, Query-Allocation `GL_AllocOcclusionQuery` (in
   `Mod_LoadWorld`) und Mirror-/Portal-Sichten (`gl_subview.cpp`). Die genaue
   Query-Auswertung liegt im Renderer; sie ist nicht Teil des Engine-Modells.
5. **Engine-seitig:** `Mod_BoxVisible` (`mod_bmodel.c:1312`) prüft Boxen über
   `Mod_BoxLeafnums` gegen PVS; Server nutzen FatPVS/PHS in
   `sv_game.c`/`server`-Soundpfaden. Der Server hält `fatpvs`/`fatphs`-Puffer
   in Größe `(MAX_MAP_LEAFS+7)/8` (`xash3d/engine/server/sv_game.c:31-32`,
   `:4236`).

**Formatfolge:** Ein Zell-/Chunk-Format kann die PVS-Berechnung nicht einfach
1:1 übernehmen; es muss entweder weiterhin eine globale PVS-Matrix in
Leaf-Reihenfolge liefern oder eine explizite Zell-/Portal-Sichtbarkeit
definieren. Die aktuelle Renderer-API (`ENGINE_SET_PVS`, `visarray`) erwartet
weiterhin ein `byte[]`-PVS mit globalen Cluster-Indizes.

## 8. Kollision und Physik

### 8.1 Standard-Engine-Pfad (BSP-Hulls)

`xash3d/engine/server/sv_world.c:174` (`SV_HullForBsp`) wählt anhand der
Entity-Größe eine der vier Hulls (`model->hulls[0..3]`). `SV_HullForEntity`
(`:246`) nutzt für `SOLID_BSP`/`SOLID_PORTAL` die BSP-Hull, sonst eine
temporäre Box. `SV_ClipMoveToEntity` (`:821`) transformiert Start/Ziel in
Modellkoordinaten und führt `PM_RecursiveHullCheck` aus. `SV_TestEntityPosition`
(`xash3d/engine/server/sv_phys.c:184`) prüft auf Startsolid. Die Hull-Daten
kommen aus dem Engine-Loader (`Mod_LoadClipnodes`, `Mod_MakeHull0`), inklusive
16/32-Bit-Konvertierung und Bounds (`hulls[4]`, `clip_mins/maxs`).

### 8.2 PrimeXT-Override und PhysX

PrimeXT registriert `physics_interface_t` in `server/physic.cpp:308` und
überschreibt damit unter anderem:

- `SV_ClipMoveToEntity` (`server/physic.cpp:108`) → `WorldPhysic->SweepTest`.
- `SV_ClipPMoveToEntity` (`:123`) → `SweepTest` für die Player-Movement-Seite.
- `SV_ProcessModelData` → `SV_ProcessWorldData` (Materialien/Landscapes).
- `SV_TestEntityPosition` (Implementierung in `server/physic.cpp:1225` für
  PrimeXT-Entities; die Engine-Funktion bleibt als Fallback vorhanden).

`WorldPhysic` ist standardmäßig `CPhysicPhysX` (`server/physx/physx_impl.cpp:63`),
kann aber per `sv_allow_PhysX 0` auf `NullPhysic` umgeschaltet werden
(`server/game.cpp:543`, `physx_impl.cpp:97-101`). Die PhysX-Initialisierung
(`InitPhysic`, `:89`) erzeugt Foundation, Physics, Cooking, Dispatcher und Scene
mit `sanityBounds` ±32768 und Gravitation `(0,0,-800)`. Die Weltkollision wird
nicht aus dem BSP-Hull-Baum, sondern aus dem gerenderten `model_t` erzeugt:

- `BuildCollisionTree` (`physx_impl.cpp:2243`) trianguliert
  `worldmodel->surfaces` (ohne `SURF_DRAWTURB`/`SURF_DRAWSKY`) über
  `surfedges`/`edges` und baut einen `PxTriangleMesh` aus
  `model->vertexes[0].position` und PxU32-Indizes; Ergebnis wird als
  `cache/maps/<map>.bin` gekocht.
- `CheckBINFile`/`FLoadTree` (`:2052`, `:2089`) prüfen Zeitstempel gegen
  `maps/<map>.bsp` und laden sonst den Cache neu; `SetupWorld` (`:2333`) fügt den
  statischen Actor in die Szene ein.
- `SweepTest` (`:2629`) löst Entity-Traces gegen Actors/Shapes auf;
  `ConvexMeshFromBmodel`/`TriangleMeshFromBmodel` erzeugen Shapes für
  Brush-Entities; Studio-Modelle werden über `ConvexMeshFromStudio`/
  `TriangleMeshFromStudio` behandelt.
- Der Engine-Stringpool (`sv_game.c:2988-3320`) hat auf 64-Bit einen separaten
  dynamischen Stringpool/`pStringBase`-Logik; PrimeXT-`physics_interface_t`
  stellt `SV_AllocString`/`SV_MakeString`/`SV_GetString` bereit
  (`server/physic.cpp:326-337`).

**Risiko:** Ein neues Format, das Collision aus Renderdaten ableitet, verändert
das Laufzeitverhalten von PhysX und BSP-Hulls gleichzeitig. Die Trennung
„Render-Mesh vs. Collision-Hull/Content“ ist im neuen Formatstruktur
ausdrücklich vorzusehen; der aktuelle Code kann beides nur über BSP-Flags
(`SURF_DRAWTURB`, `SURF_DRAWSKY`, `TEX_SPECIAL`) unterscheiden.

## 9. Map-Compiler-Pipeline und Werkzeuge

### 9.1 Stufen und Datenfluss

| Werkzeug | Quellen | Eingabe → Ausgabe | Hauptfunktionen |
| --- | --- | --- | --- |
| `pxcsg` | `utils/pxcsg/*` | `.map` → `.bsp` (BSP30/XASH v4) + `.prt`/Hull-Dateien | `LoadMapFile` (`map.cpp:1406`), `ParseMapEntity`, `ParseBrush`, `CreateBrush`, `ProcessModels`, `WriteBSP` (`qcsg.cpp:591`), `WriteMiptex` (`textures.cpp:411`) |
| `pxbsp` | `utils/pxbsp/*` | `.bsp` (CSG-Zwischenstand) → `.bsp` (BSP-Baum) | `ProcessFile`, `LoadBSPFile` (`qbsp.cpp:454`), `SolidBSP`, `WriteBSPFile` (`writebsp.cpp:774`) |
| `pxvis` | `utils/pxvis/*` | `.bsp` + `.prt` → `.bsp` (PVS/PHS + Ambient-Sounds) | `LoadBSPFile` (`qvis.cpp:692`), `LoadPortals`, `CalcVis`, `CalcAmbientSounds`, `WriteBSPFile` (`:708`) |
| `pxrad` | `utils/pxrad/*` | `.bsp` (+ `.rad`, Texturen, Modelle) → `.bsp` (+ Lighting/XASH/PXED) | `LoadBSPFile` (`qrad.cpp:3251`), `ParseEntities`, `TEX_LoadTextures`, `RadWorld`, `WriteBSPFile` (`:3286`) |

Die Stufen kommunizieren ausschließlich über BSP30-Dateien und die globalen
`d*`-Arrays aus `utils/common/bspfile.cpp`. `pxcsg -onlyents` lädt ein
bestehendes `.bsp` (`qcsg.cpp:810`) und schreibt nur Entities/Extension zurück;
`pxvis` und `pxrad` laden und schreiben das BSP vollständig neu, wobei bekannte
XASH-Extra-Lumps und `g_primextdata` über `WriteBSPFile` erhalten bleiben.

### 9.2 Map-Eingabe

`pxcsg/map.cpp` unterstützt die in `g_sMapType` (`map.cpp:26-32`) benannten
Formate Worldcraft 2.1, Valve Hammer 3.4, Radiant und QuArK; `LoadScriptFile`,
`ParseMapEntity` und `ParseEpair` lesen Text-Key-Value-Blöcke und Brush-Side-
Definitionen. Patches werden in `patch.cpp` verarbeitet. **HammerTime-Formate
wie VMF, JMF und RMF werden von `pxcsg` nicht gelesen**; dessen eigener
VMF/JMF/RMF-Import liegt in `utils/hammertime` (siehe Editor-Audit). Ein neues
Format muss daher entweder einen eigenen Importer im Compiler erhalten oder
über eine klar versionierte `.map`-Brücke aus HammerTime gespeist werden.

### 9.3 CLI und Buildoptionen

Alle vier Werkzeuge haben handgeschriebene `argv`-Parser im Stil `-dev`,
`-threads`, `-compat`, `-epsilon`, `-fast` usw. (`qcsg.cpp:646`, `qbsp.cpp:523`,
`qvis.cpp:560`, `qrad.cpp:2834`). Es gibt keinen Schalter für ein Ausgabeformat;
`utils/CMakeLists.txt` baut `pxcsg`, `pxbsp`, `pxvis`, `pxrad` mit festem
BSP30-Ziel (`BSPVERSION = HLBSP_VERSION` in `utils/common/bspfile.h:8`).
`pxrad` hat eine CMake-Option `COMPATIBILITY_TYPE` mit `p2` (Default), `p1`
(Paranoia) und `goldsrc`, die Compile-Definitionen wie `HLRAD_PSAVIOR`,
`HLRAD_GOLDSRC`, `HLRAD_DELUXEMAPPING`, `HLRAD_VERTEXLIGHTING`,
`HLRAD_AMBIENTCUBES`, `HLRAD_COMPUTE_VISLIGHTMATRIX` setzt
(`utils/pxrad/CMakeLists.txt`). GoldSrc-Kompatibilität erzeugt keine
PXED-/HDR-Daten und hat reduzierte Limits.

### 9.4 Limits, Validierung, Overflow-Verhalten

Die Werkzeuge nutzen große globale Arrays in `utils/common/bspfile.h:97-163`
(`g_dmodels`, `g_dvisdata`, `g_dleafs`, `g_dplanes`, `g_dvertexes`,
`g_dnodes`, `g_texinfo`, `g_dfaces`, `g_dclipnodes`, `g_dedges`,
`g_dsurfedges`, `g_dmarkfaces`, `g_dfaceinfo`, `g_dcubemaps`,
`g_dworldlights`). Die Kompilierung ist damit nicht speicherdynamisch und
prüft Overflow überwiegend mit `COM_FatalError` an den Schreibstellen, z. B.
`writebsp.cpp:245-251` (Leafs), `:346-347` (Faces), `:359-360` (Surfedges),
`:403-404` (Nodes), `:139-140` (Planes), `:169-170` (Texinfo); `pxbsp` nutzt
zusätzlich interne Arrays (`MAX_INTERNAL_MAP_PLANES`, `MAX_INTERNAL_MAP_TEXINFO`,
`g_mapbrushes`, `markfaces`, `g_edgefaces`, `hvertex`) mit teils eigener
Fehlerprüfung (`brush.cpp`, `writebsp.cpp`, `surfaces.cpp`, `solidbsp.cpp`).
`pxcsg` prüft Welt-/Entity-Grenzen gegen `WORLD_MINS = -32768` und
`WORLD_MAXS = 32768` (`brush.cpp:1147-1173`, `map.cpp:1189-1194`) und die
Entity-String-Grenze `MAX_MAP_ENTSTRING` (`map.cpp:1529`).

Wichtige Tools-spezifische Größen: `MAX_MAP_BRUSHES = 68000`,
`MAX_INTERNAL_MAP_PLANES = 524288`, `MAX_INTERNAL_MAP_TEXINFO = 262144`,
`MAX_MAP_PORTALS = 65536`, `MAX_MAP_ENTSTRING = 0x200000`
(`utils/common/bspfile.h:57-80`). Die Tools arbeiten mit denselben
`MAX_MAP_LEAFS`-Werten wie der PrimeXT-Zweig von `bspfile.h` (32768), nicht mit
den größeren `XASH_ENGINE`-Werten; ein Quellcode-Kommentar in `writebsp.cpp:245`
weist ausdrücklich auf die Xash3D-Erweiterung hin.

### 9.5 Bestehende Tests und Beispiele

`tests/` enthält keine Compiler-Unit-Tests, sondern Standalone-Format-/HDR-Tests
und Python-Integrationen (siehe Abschnitt 11). `game_dir/devkit/example_maps/`
enthält 15 `.map`-Beispiele (`dsp_test.map`, `env_cubemap.map`,
`func_physbox.map`, `terrain_test.map` usw.), die als manuelle Fixtures dienen.
Es gibt kein automatisches CTest-Target; die Integrationen werden über die
Devkit-Binaries aufgerufen.

## 10. Materialien, Shader und dynamische Lichter

- Materialbeschreibungen werden als Textdateien (`materials.def`/`.mat`) über
  `COM_LoadMaterials` (`game_shared/material.cpp:360`) geladen. Der Client ruft
  dies aus `client/render/gl_rmisc.cpp:45` (`CL_LoadMaterials`) auf; der Server
  initialisiert seine Materialkopien über `SV_InitMaterials`
  (`server/sv_materials.cpp:39`, aufgerufen in `server/game.cpp:953`).
- `material_t` (`common/com_model.h:752-756`) verknüpft `texture_t` mit
  `matdef_t` und renderer-internem `mbrushmaterial_t`; `texture_t::material`
  zeigt zurück. `Mod_LoadWorldMaterials` (`gl_world_new.cpp:128`) baut pro
  Welttextur diffuse/normal/gloss/luma/height-Texturen auf und nutzt
  `CL_FindMaterial`.
- Brush-Flags (`BRUSH_TRANSPARENT`, `BRUSH_FULLBRIGHT`, `BRUSH_HAS_DETAIL`,
  `BRUSH_HAS_BUMP`, `BRUSH_HAS_SPECULAR`, `BRUSH_TWOSIDE`, `BRUSH_CONVEYOR`,
  `BRUSH_GLOSSPOWER`, `BRUSH_REFLECT`, `BRUSH_UNDERWATER`, `BRUSH_HAS_LUMA`,
  `BRUSH_HAS_ALPHA`, `BRUSH_LIQUID`, `BRUSH_MULTI_LAYERS`,
  `BRUSH_HAS_HEIGHTMAP`) sind in `common/com_model.h` definiert und werden aus
  Material/Textur-Eigenschaften abgeleitet.
- Statische Weltlichter kommen aus `LUMP_WORLDLIGHTS` (`dworldlight_t`,
  `emit_surface/point/spotlight/skylight`, Style, Intensität, Normale, Radius,
  Leaf/Face/Modell). Der Renderer lädt sie in `Mod_LoadWorldLights`
  (`gl_world_new.cpp:472`) und markiert sichtbare Lichter in
  `R_MarkVisibleLights` (`:2429`). Dynamische Lichter kommen aus dem
  Netzwerk/Engine-Protokoll (`MAX_DLIGHTS = 32`, `MAX_ELIGHTS = 128` in
  `xash3d/engine/common/protocol.h:126-127`; Renderer verarbeitet
  `MAX_DLIGHTS = 64` pro Frame, `client/render/gl_local.h:53`).
- Schatten: `client/render/gl_shadows.cpp`/`gl_dlight.cpp` nutzen
  `ENGINE_SET_PVS` und Licht-/Shadow-Pässe; statische Shadowmaps aus
  `LUMP_SHADOWMAP` sind in P2/PrimeXT laut `supported_formats.md` historisch
  unbenutzt. HDR-Lichtpfade sind in den `plans/docs/hdr-*.md` beschrieben.

## 11. Limit-Tabelle und Abweichungen

### 11.1 Engine- gegenüber PrimeXT-/Tool-Sicht

Die folgenden Werte stehen in `xash3d/common/bspfile.h` in zwei
`#if defined(XASH_ENGINE)`/#else-Zweigen. PrimeXT-Client/Server/Tools
kompilieren die PrimeXT-Sicht; der Engine-Loader die Engine-Sicht. Dadurch kann
ein BSP, das der Engine akzeptiert, in PrimeXT-Tools/Client an anderen Grenzen
scheitern (und umgekehrt).

| Konstante | Engine (`XASH_ENGINE`, Zeile) | PrimeXT/Tools (Zeile) | Konkrete Wirkung |
| --- | ---: | ---: | --- |
| `MAX_MAP_MODELS` | 2048 (nur `mapstats`) | 8192 | Embedded Models/Submodelle; Tools können mehr schreiben als Engine-Anzeige. |
| `MAX_MAP_ENTITIES` | 8192 | 32768 | Engine/netzwerknahe Obergrenze vs. Compiler-/Tool-Grenze. |
| `MAX_MAP_PLANES` | 131072 | 65536 | Plane-Lump; Tools begrenzen früher. |
| `MAX_MAP_NODES` | 262144 | 32767 | BSP-Knoten; PrimeXT-Sicht ist auf 16-Bit-Kindindizes/negative Leafs ausgelegt. |
| `MAX_MAP_CLIPNODES` | 524288 (BSP2; HLBSP 32767) | 32767 (plus `MAX_MAP_CLIPNODES32 1048576`) | 16-Bit-Clipnodes vs. BSP2-32-Bit. |
| `MAX_MAP_LEAFS` | 131072 | 32768 | PVS-/Leaf-Arrays in Client/Engine/Server (`g_visdata`, `pvsarray`, `fatpvs`). |
| `MAX_MAP_VERTS` | 524288 | 65535 | 16-Bit-Edge-/Vertex-Indizes im klassischen BSP. |
| `MAX_MAP_FACES` | 262144 | 65535 | Face-/Markface-Indizes; 16-Bit in klassischen Strukturen. |
| `MAX_MAP_MARKSURFACES` | 524288 | 65535 | Leaf-Marksurfaces. |
| `MAX_MAP_TEXINFO` | `MAX_MAP_FACES` (262144) | 32768 | Texinfo; 16-Bit-Face-Texinfo in BSP30. |
| `MAX_MAP_EDGES` | 1048576 | 1048576 | gleich. |
| `MAX_MAP_SURFEDGES` | 2097152 | 2097152 | gleich. |
| `MAX_MAP_TEXTURES` | 2048 | 8192 | Eingebettete Texturen. |
| `MAX_MAP_MIPTEX` | 32 MiB | 32 MiB | Embedded Texture-Daten. |
| `MAX_MAP_LIGHTING` | 32 MiB | `0x7a12000` ≈ 122 MiB (Quellkommentar: „120 Mb“) | Lightmap-Lump inkl. Deluxemap/Erweiterungen. |
| `MAX_MAP_VISIBILITY` | 16 MiB | 32 MiB | Komprimierte PVS-Daten. |
| `MAX_MAP_FACEINFO` | 8192 | 8192 | Landscape/Faceinfo. |

Weitere relevante Laufzeitlimits (nicht BSP-spezifisch, aber formatrelevant):
`MAX_EDICTS`/`MAX_MODELS` sind protokollabhängig (`MAX_MODEL_BITS`/
`MAX_ENTITY_BITS` in `xash3d/engine/common/protocol.h:110-118`),
`MAX_MAP_ENTSTRING = 2 MiB`,
`MAXLIGHTMAPS = 4`/`LM_STYLES = 4`, `MAXDYNLIGHTS = 8`
(`common/com_model.h:39`), `MAX_BOX_LEAFS = 256` (`com_model.h:576`),
`MAX_SORTED_FACES = 32768`, `MAX_LIGHTMAPS = 256`, `MAX_DLIGHTS = 64`
(Renderer). `game_dir/gameinfo.txt` begrenzt die tatsächlichen Entity-Slots
(2048 in PrimeXT); `documentation/docs/eng/engine_limits.md` dokumentiert die
Gesamtheit.

### 11.2 Format- und Laufzeitfolgen

- 16-Bit-Indizes und `d*`-Strukturen (Faces, Edges, Markfaces, Clipnodes,
  Node-Kinder) begrenzen BSP30; `QBSP2` umgeht sie nur teilweise (Engine, nicht
  Tools/Client-Renderer-Parser, nicht PrimeXT-Materialpfad).
- Koordinaten sind `float` (Vertex/Plane) mit Compiler-Weltgrenze ±32768;
  Netzwerk-/Entity-Koordinaten werden zusätzlich durch das Engine-Protokoll
  begrenzt.
- Lighting hat eine harte 4-Style-Grenze pro Face (`MAXLIGHTMAPS`), auch die
  HDR-Chunks spiegeln diese Grenze.
- `MAX_MAP_LEAFS` ist kritisch für feste PVS-Puffer in Engine/Client/Server;
  eine Erhöhung erfordert alle diese Puffer und Protokoll-/Cluster-Indizes.

## 12. Build-, Test- und CI-Befund

### 12.1 Ausgeführte Befehle und Ergebnisse

Im Root `/home/masterbee/Dokumente/GitHub/PrimeXT-GM`:

| Befehl | Ergebnis |
| --- | --- |
| `cmake --build build --parallel "$(nproc)"` | Exit 0 (inkrementell); CMake meldete `Building for 64-bit` und `Build info up to date: a9ce527-dirty`. |
| `cd xash3d && python3 waf build -j"$(nproc)"` | Exit 0; `'build' finished successfully (0.533s)` (inkrementell). |
| `cmake --build build/hlam --parallel "$(nproc)"` | Exit 0 (inkrementell; nur UpdateProjectInfo). |
| `dotnet build utils/hammertime/HammerTime.Desktop/HammerTime.Desktop.csproj -c Release --no-restore` | Exit 0, 0 Warnungen, 0 Fehler. |
| `dotnet build utils/hammertime/HammerTime.sln -c Release -p:Platform=x64 -p:EnableWindowsTargeting=true --no-restore` | Exit 0, 273 Warnungen (überwiegend MSB3243/MSB3245 Legacy-Referenzen), 0 Fehler. |
| `g++ -std=c++17 -fsanitize=address ... tests/<unit>.cpp` + Ausführung | Alle sechs Standalone-Tests Exit 0: `bsp_extdata_test`, `hdr_vertexlight_test`, `hdr_probe_test`, `photometry_test`, `debug_draw_batch_test`, `utils_mathlib_header_test`. `bsp_extdata_test` und `photometry_test` sind assertion-only (keine Ausgabe). |
| `python3 tests/hdr_lightmap_integration.py --tools build/Debug/primext/devkit --output <scratch>` | Exit 0; `All compiler integration checks passed: 2416 HDR samples, max radiance 102656.` |
| `python3 tests/hdr_probe_integration.py --tools build/Debug/primext/devkit --output <scratch>` | Exit 0; PASS-Zeile für HDR-Probes, Budget, Styles, Determinismus, LDR-Erhalt, Stale-Chunk-Entfernung. |
| `python3 tests/environment_light_integration.py --tools build/Debug/primext/devkit --output <scratch>` | Exit 0; `All environment illuminance integration checks passed.` |
| `python3 tests/hdr_vertexlight_integration.py --tools ... --model ...` | **nicht ausgeführt**: im Checkout keine `.mdl`-Datei vorhanden (`find game_dir -iname '*.mdl'` leer); Test braucht ein externes eingebettetes Modell. |

Artefakte lagen zum Prüfzeitpunkt vor: `build/Debug/primext/bin/client_amd64.so`,
`server_amd64.so`, `build/Debug/primext/devkit/pxcsg|pxbsp|pxvis|pxrad`,
`xash3d/build/engine/libxash.so`, `ref/gl/libref_gl.so`,
`filesystem/filesystem_stdio.so`, `game_launch/xash3d`,
`build/hlam/hlam`, `build/hammertime/linux-x64/HammerTime.Desktop` und
`mod/sdk/tracy/tracy-profiler`. `mod/` ist nur ein Staging-Snapshot und kein
Quellbeleg.

**Nicht verifiziert:** kein vollständiger Clean-Rebuild, kein Windows-Build in
dieser Umgebung, kein In-Game-Start, kein visueller Renderer-Test und kein
`hdr_framebuffer_test` (Windows-only). Die vorhandenen Standalone-/
Integrationstests ersetzen diese Prüfungen nicht.

### 12.2 Test- und CI-Abdeckung

- `tests/` (Root) deckt PXED-Format, HDR-Lightmaps/-Probes/-Vertexlicht,
  Photometrie, Debug-Draw und Header-Kompatibilität ab; es gibt keine
  Engine-Loader-Unit-Tests für BSP30/BSP2/BSPX/fehlerhafte Lumps und keine
  Compiler-Tests für Kartenlimits.
- Xash3D hat eigene Tests unter `xash3d/filesystem/tests/`, aber im Root-Build
  kein CTest; die modifizierte `filesystem`-Schicht ist nur indirekt über
  Builds/Betrieb verifiziert.
- PrimeXT-CI (`.github/workflows/nightly-builds.yml`) baut
  `windows-x86-debug`, `windows-x64-debug`, `windows-x64-release`,
  `linux-x64-debug` und Android Debug; Android baut mit NDK 26.1 und
  `arm64-v8a`, `x86_64`, `armeabi-v7a` (`android/app/build.gradle:27`).
- Xash3D-CI (`.github/workflows/c-cpp.yml`) baut viele Architekturen, darunter
  explizit `i386` (Linux/Windows) und `armhf`; Flatpak `Compat.i386` ist
  optional. **Für eine 64-Bit-Only-Policy müssen diese Matrizen bereinigt
  werden.**
- HammerTime-CI (Submodul) baut Windows x86/x64 und (untracked) Linux
  portable Libraries; Details im Editor-Audit.

### 12.3 Buildmatrix und Lücken (Windows x86_64 / Linux x86_64)

| Projektteil | Windows x64 | Linux x64 | Lücke / Maßnahme |
| --- | --- | --- | --- |
| Engine (`xash3d`) | waf/MSVC, in xash3d-CI matrix | waf/GCC, lokal inkrementell verifiziert | 32-Bit-Jobs (i386/armhf usw.) entfernen; Windows-x64-Clean-Build in Phase 1 nachholen. |
| PrimeXT-Client/Server/Tools | CMake/Ninja, `windows-x64-debug`/`-release` in Nightly-CI | CMake/Ninja, `linux-x64-debug`; lokaler Debug-Build verifiziert | Linux-x64-Release-Job fehlt in der Nightly-Matrix; `windows-x86-debug` entfernen; kein In-Game-Test in CI. |
| Map-Compiler (`pxcsg/pxbsp/pxvis/pxrad`) | CMake/MSVC, Teil des PrimeXT-Builds | CMake/GCC, lokaler Build und Integrationstests verifiziert | Kein eigener Compiler-CI-Job; negativ-/Golden-Tests fehlen. |
| HammerTime | WinForms + Avalonia-Host (`win-x64` publizierbar) | nur Avalonia-Prototyp `net10.0` (Build verifiziert); WinForms nicht lauffähig | Linux-Editor ist noch nicht funktional; `dotnet-build-linux.yml` baut nur portable Libraries; x86-CI entfernen. Details im Editor-Audit. |
| HLAM (Asset-Tool, nicht Kartencompiler) | Qt5/DLL-Paket laut Staging-Vertrag | Qt5/Launcher, Build verifiziert | Kein eigener CI-Nachweis im Root; für den neuen Formatstrang nur mittelbar relevant. |
| Validator | **existiert noch nicht** | **existiert noch nicht** | Phase 2 verlangt ein eigenes Diagnose-/Validator-Tool; vorhandene Prüfungen sind `tests/bsp_extdata_test`, Python-Integrationen und der Engine-Loader. |
| Tracy/Profiler | optional | optional | Kein Bestandteil des neuen Formats; 64-Bit-only-Policy gilt auch hier. |

## 13. 64-Bit-Only-Audit

### 13.1 Aktuelle 32-Bit-Spuren

| Bereich | Fundstelle | Befund / Entfernungsschritt |
| --- | --- | --- |
| PrimeXT-Presets | `CMakePresets.json` | `windows-x86-debug`, `windows-x86-release`, `linux-x86-debug` mit `x86-windows-static`/`x86-linux` entfernen oder als verboten markieren. |
| PrimeXT-CMake | `CMakeLists.txt:57-61` | Meldet nur „Building for 32-bit“; für Phase-Ziel auf `CMAKE_SIZEOF_VOID_P EQUAL 8` prüfen und sonst `FATAL_ERROR` (oder bewusst nur Dokumentation). |
| PrimeXT-CI | `.github/workflows/nightly-builds.yml:20-30` | `windows-x86-debug`/`devenv_arch: amd64_x86` entfernen; Windows x64 + Linux x64 behalten. |
| PrimeXT-ABI/Strukturen | `common/com_model.h:157-180, 597-620, 771, 968-973`; `game_shared/pm_defs.h:170-175` | 32-Bit-Zweige (`!XASH_64BIT` komprimierte Node-Kinder, `MODEL_QBSP2`-Kompression, Textur-/Extra-Reserven, `sztexturename`-Größe) entfernen; statische Größenprüfungen auf 64-Bit fixieren. Achtung: Game-DLL-Schnittstelle und `pmove`-Layout ändern sich dadurch; neue ABI-/Protokollversion nötig. |
| PrimeXT-Laufzeit | `client/entity.cpp:658` (`reinterpret_cast<size_t>(pTemp)`) | Pointer-zu-Float-Seed ist plattformabhängig; durch stabile ID/Frame-Zähler ersetzen, nicht nur casten. |
| Xash-Waf | `xash3d/wscript:190-194, 314-319` | `-4/--32bits`, `FORCE32`, `amd64_x86`/`x86`-MSVC-Ziele entfernen; `-8`/64-Bit als Default und einzige unterstützte Variante. |
| Xash-CI | `xash3d/.github/workflows/c-cpp.yml:15-52` | `i386`, `armhf` und `Compat.i386`-Flatpak aus dem Pflicht-/Releasepfad nehmen; 32-Bit-Only-Plattformen (sailfish armv7hl, psvita armv7hf, Android multiarch inkl. 32-Bit) politisch entscheiden. |
| Android | `android/app/build.gradle:27` | `armeabi-v7a` aus `abiFilters` entfernen; `arm64-v8a`/`x86_64` behalten. |
| Xash-Code | `xash3d/engine/server/sv_game.c:2988-3320` (19 `XASH_64BIT`-Stellen), `engine/common/mod_bmodel.c:3497-3545`, `engine/client/dll_int/cl_game.c:4023-4030`, `common/bspfile.h`/`bspfile.h`-Zweige | 32-Bit-Stringpool-/Node-/SDL-Sonderpfade entfernen und 64-Bit-Pfad als einzigen belassen; `MODEL_QBSP2`-32-Bit-Sonderfälle nur noch als Datei-Kompatibilität, nicht als Pointer-Kompression. |
| Xash-FreeVGUI | `xash3d/wscript:138-140` | `3rdparty/freevgui` wird nur für `DEST_CPU == 'x86'` (32-Bit) gebaut; 64-Bit-Strategie (statisch/entfernen/neue VGUI-Lösung) muss entschieden und implementiert werden. |
| GoldSrc-Kompatibilität | `engine/client/dll_int/cl_game.c:4023-4030`; Legacy-SDK-Header/Plugins | 32-Bit-GoldSrc-Game-DLLs können nicht in einen 64-Bit-Engine-Prozess geladen werden; 64-Bit-Neubau der Game-DLLs und klare ABI-/Mod-Kompatibilitätsgrenze dokumentieren. |
| Werkzeuge | `utils/` | Tools sind heute 64-Bit-Host-Binaries; statische `size_t`-Nutzung ist unkritisch, aber feste 32-Bit-BSP-Offsetgrenzen (`WriteBspLump` prüft `INT32_MAX`) bleiben Formatgrenze. `ENABLE_STATIC_CRT_LINKING`/MSVC-x86-Toolchains in CMake prüfen. |
| HammerTime | `utils/hammertime/*.sln`, `Sledge.DataStructures.csproj`, `Sledge.Editor.csproj`, `cimgui_x86.dll`, CI | x86-Solution-/csproj-Konfigurationen, `PlatformTarget x86`, `cimgui_x86.dll`, Windows-CI `arch: [x86, x64]`, NSIS-x86-Pakete entfernen; Details im Editor-Audit. |
| Externe 32-Bit-Artefakte | `xash3d/scripts/flatpak/su.xash.Engine.Compat.i386.yml`, `xash3d`-CI `i386`/`armhf`, `android/app/build.gradle` | Als externe/optionale Kompatibilität kennzeichnen oder aus dem neuen Releasevertrag streichen; nicht mit dem neuen 64-Bit-Format mischen. |

### 13.2 Empfohlene Reihenfolge

1. **Policy-Guard:** CMake konfiguriert nur noch 64-Bit (`CMAKE_SIZEOF_VOID_P == 8`);
   xash3d-waf lehnt 32-Bit-Ziele ab; CI-Matrizen und Presets werden bereinigt.
2. **ABI-Freeze:** `com_model.h`, `pm_defs.h`, `cdll_int.h`, `physint.h` und
   `render_api.h` auf 64-Bit-Strukturen festlegen; statische Assertions und
   neue Interface-/Protokollversionen; 32-Bit-Kompressionszweige entfernen.
   Dabei klar dokumentieren, dass alte 32-Bit-Game-DLLs nicht mehr ladbar sind.
3. **Engine-Code bereinigen:** `sv_game.c`-Stringpool auf 64-Bit-Pfad
   vereinfachen, `cl_game.c`-Windows-x86-SDL2-Sonderfall, `mod_bmodel.c`-
   Node-Kompression und Android-`!XASH_64BIT`-Pfade entfernen.
4. **Tools/Editor/Assets:** x86-Presets, x86-CS-Projekte, `cimgui_x86.dll`,
   x86-Installer, Android-`armeabi-v7a` und i386-Flatpak aus dem
   Standard-Release entfernen; verbleibende Fremdartefakte dokumentieren.
5. **Verifikation:** Clean-Build Windows x64 + Linux x64, Standalone-/Integrationstests,
   Game-Start mit neu gebauten 64-Bit-Game-DLLs; Release-Paketliste prüfen.

## 14. Windows-/Linux-Parität (Kurzbestand)

| Bereich | Windows | Linux | Bewertung |
| --- | --- | --- | --- |
| PrimeXT-Build | CMake/Ninja, MSVC-Pfade in `CMakeLists.txt`/`client/CMakeLists.txt`/`server/CMakeLists.txt`, `dbghelp` in Tools | CMake/Ninja, `pthread`/`dl`, GCC/Clang | Kern-CMake ist portabel; Windows-spezifische Flags und `dbghelp` sind gekapselt. |
| Engine | waf/MSVC, `.dll`-Laden | waf/GCC, `.so`-Laden, SDL2/PKG-Sysroot | waf-Code ist plattformübergreifend; Unterschiede bei DLL-Endungen, SDL2-x86-Sonderfall, FreeVGUI. |
| Launcher | `game_launcher` nutzt `WIN32`-Executable und `#if XASH_WIN32`-Zweige | POSIX-Build über CMake | Launcher-Code enthält Windows-spezifische Start-/Pfadzweige. |
| Tools | MSVC `.rc`/`dbghelp`, `.exe` | GCC, `pthread`/`dl`, keine Resource-Dateien | CLI/Tool-Logik ist portabel; CrashHandler/Resource-Dateien unterscheiden sich. |
| HLAM | Qt5 `HLAM.exe`, DLLs/Plugins | Qt5 `hlam.bin` mit Launcher, `.so`/Plugins | Staging behandelt beide Layouts; Qt-Abhängigkeiten sind plattformspezifisch. |
| HammerTime | WinForms/D3D11/SharpDX/Vortice; Avalonia-Prototyp mit D3D11 | nur Avalonia-Prototyp (Vulkan); Kernbibliotheken teils `net10.0` | Legacy-Editor ist Windows-only; Avalonia-Port ist der vorgesehene Paritätspfad. |
| Packaging | `.dll`/`.exe`, `cimgui_x64/x86.dll`, NSIS-Installer | `.so`, `libcimgui.so`/NuGet-RID, Shell-Launcher | Noch keine gemeinsame Paketierung; Release-/Pfadregeln müssen vereinheitlicht werden. |

## 15. Lizenz- und Abhängigkeitsinventar (Auszug)

| Komponente | Lizenz / Hinweis | Beleg |
| --- | --- | --- |
| PrimeXT-Kern | Überwiegend GPLv3-or-later in neueren Dateien; viele Legacy-Dateien tragen Valve/Id-Copyright mit dem Hinweis „All other use, distribution, or modification is prohibited without written permission from Valve LLC“. **Im Root fehlt eine Top-Level-`LICENSE`/`COPYING`-Datei.** | z. B. `client/ammo.cpp:1-14`, `client/cdll_int.cpp:1-14`, `common/hdr_*.h` (SPDX GPL-3.0-or-later), `utils/pxcsg/qcsg.cpp`; `git ls-files` enthält keine Root-Lizenzdatei. |
| Xash3D FWGS Fork | Quellen tragen GPLv3-Header (Engine-Komponenten); im Checkout ebenfalls keine Top-Level-Lizenzdatei gefunden. | z. B. `xash3d/engine/common/mod_bmodel.c:1-16`; `ls xash3d` ohne `LICENSE`. |
| Map-Compiler | Valve/Id-abgeleitete Legacy-Basis; Header in `utils/common/bspfile.h`, `utils/pxcsg/*.cpp` (Valve LLC / Id Software Hinweise) erhalten. | `utils/common/bspfile.h:1-10`, `utils/pxcsg/map.cpp:1-12`. |
| HLAM | Half-Life Asset Manager License (MIT-artig mit Nicht-Verkaufs-/Sublizenz-Beschränkung); Third-Party-Liste in `utils/hlam/docs/third-party-dependencies.md`. | `utils/hlam/LICENSE.md:1-30`, `utils/hlam/README.md:155-157`. |
| HammerTime | BSD-3-Clause (Daniel Walder). | `utils/hammertime/LICENSE:1-30`. |
| Tracy | BSD-3-Clause (Bartosz Taudul). | `external/tracy/LICENSE:1-12`. |
| vcpkg-Direktabhängigkeiten | `fmt` (MIT), `imgui` (MIT), `cgltf` (MIT), `miniz` (MIT), `rapidjson` (MIT/BSD-ähnlich), `physx` 4.1.2#6 (NVIDIA PhysX-Lizenz; beim Ausliefern Lizenztext/Notices prüfen). | `vcpkg.json:1-40`; Lizenzen in den jeweiligen vcpkg-Ports. |
| HLAM-Laufzeit | Bundled Qt5 (LGPLv3/GPLv3 je nach Build; beim Verteilen Quell-/Lizenzangebot prüfen) und OpenAL (LGPL); Staging kopiert die Bibliotheken nach `mod/sdk/hlam/`. | `scripts/stage_mod.sh` HLAM-Block; `utils/hlam/docs/third-party-dependencies.md`. |
| HammerTime-Laufzeit | AvAlonia (MIT), Veldrid (MIT), SharpDX (MIT), Vortice (MIT), ImGui.NET (MIT), `cimgui` (MIT), `Sledge.Formats` (MIT), `Veldrid.ImageSharp`/SixLabors.ImageSharp (Lizenz vor Redistribution prüfen). | `utils/hammertime/*.csproj`; NuGet-Paketmetadaten. |
| Sonstiges | `external/vcpkg`, `external/tracy` sind Submodule; `documentation/node_modules` enthält entwicklungsseitige NPM-Pakete (nicht Teil des Spiel-Runtimes). | `.gitmodules`, `documentation/package-lock.json` (nicht im Audit einzeln inventarisiert). |

**Offener Punkt:** Vor öffentlicher Distribution muss die Lizenzlage der
Valve-SDK-Dateien und der fehlenden Root-Lizenztexte juristisch geklärt und um
`LICENSE`/`NOTICE`/Third-Party-Notices ergänzt werden. Für neue Dateien des
Kartenformats gilt der SPDX-Header `GPL-3.0-or-later` gemäß `AGENTS.md`.

## 15a. HammerTime-Integrationsentscheidung

Geprüfte Alternativen: (a) eigenständiges Repository mit Git-Submodul wie
heute, (b) Kopie/Vendoring in den PrimeXT-Baum, (c) gemeinsame
Projektstruktur/Umzug der Quellen nach PrimeXT.

**Entscheidung: (a) eigenständiges Repository als Git-Submodul beibehalten,
aber mit klarer 64-Bit-/Linux-Policy und einem neuen, versionierten
Format-Provider.** Begründung:

- **Updatefähigkeit:** HammerTime ist ein aktiver Fork von
  `Duude92/hammertime` (Sledge-Ursprung); ein Submodul pinnt einen exakten
  Commit und erlaubt Upstream-Merges/Reviews, ohne PrimeXT-Historie mit
  fremden .NET-Änderungen zu vermischen. Vendoring würde Lizenz- und
  Upstream-Abgleiche erschweren.
- **Buildintegration:** Der Editor wird bereits über `scripts/build_hammertime.sh`
  in `build/hammertime/<rid>` publiziert und von `scripts/stage_mod.sh` nach
  `mod/hammertime/` gestaged. Diese Trennung bleibt erhalten; PrimeXT baut
  weiterhin Engine/Client/Server/Tools, HammerTime bleibt ein .NET-10-Projekt
  mit eigenem `global.json`.
- **Lizenznachweis:** Die BSD-3-Clause-Lizenzdatei bleibt im Submodul und
  muss bei jeder Distribution mit den Drittanbieterhinweisen (NuGet-Pakete,
  `cimgui`, Decompiler-Plugins, Qt/OpenAL nur bei HLAM) mitgeliefert werden.
  Eigene PrimeXT-Änderungen am Editor bleiben im Submodul nachvollziehbar.
- **Releaseversion:** Der Submodul-Commit ist die Hauptversion; zusätzlich
  braucht der Editor eine eigene SemVer/build-info (bisher setzt der
  Development-Workflow einen Platzhalter `2.0.7.2`). Die Editor-Version wird
  im Releasebericht zusammen mit dem gepinnten Submodul-Commit ausgewiesen.
- **Formatkopplung:** Kein Kopieren der C#-Formatlogik in den C-Kern. Die
  gemeinsame Spezifikation (Header/Chunks/Zellen/Featureflags) wird
  sprachneutral dokumentiert und durch Golden-/Validator-Tests auf beiden
  Seiten geprüft; der Editor bindet sich über `IBspSourceProvider` und die
  `px*`-Compiler-CLI an. Falls eine gemeinsame Binärbibliothek nötig wird,
  ist eine C/C++-Kernbibliothek mit C-ABI die Brücke, nicht ein zweiter
  C#-Parser als Quelle der Wahrheit.
- **Plattform:** Zielhost ist der Avalonia-Port (`net10.0`, x64); WinForms
  bleibt Übergang und wird nicht zur Voraussetzung für das neue Format.
  Details, 32-Bit-Befunde und offene Punkte: `docs/editor-integration/hammertime-audit.md`.

## 16. Offene Fragen und Risiken vor dem Format-Freeze

1. **Ein Loader statt drei Parser?** Soll das neue Format in einem gemeinsamen
   C/C++-Modul (`common/`/`engine`/`game_shared`) geparst und in stabile
   In-Memory-Strukturen überführt werden, oder bleiben getrennte Parser für
   Engine/Client/Server? Die heutige Dreifachverarbeitung ist die größte
   Konsistenz- und Wartungsquelle.
2. **BSP30-Fallback und PXED:** Bleibt BSP30 + XASH v4 + PXED als
   Kompatibilitätsformat vollständig erhalten? Wenn ja, müssen neue Formatdaten
   entweder in PXED (31-Bit-Grenzen, Lump-Größen) passen oder als eigenständige
   Datei mit klarer Version/Fallback definiert werden.
3. **Limit-Politik:** Welche Grenzen gelten künftig? Die heutige Dopplung
   Engine/PrimeXT (Leafs 131072 vs. 32768, Faces 262144 vs. 65535,
   Lightmaps 32 MiB vs. 120 MiB) muss vor dem Formatentwurf auf eine Quelle
   konsolidiert oder bewusst als „File-Format vs. Runtime-Cap“ dokumentiert
   werden.
4. **Kollision vs. Rendering:** Das neue Format braucht getrennte Render- und
   Collision-Daten (Plan fordert das). Heute leitet PhysX Collision aus dem
   Render-`model_t` ab und nutzt `SURF_DRAWTURB`/`SURF_DRAWSKY` als Filter;
   BSP-Hulls sind separat. Die Semantik für Wasser, Sky, Trigger, bewegliche
   Brush-Entities und Detailgeometrie muss explizit festgelegt werden.
5. **Kompression/Indizes:** 16-Bit- vs. 32-Bit-Indizes sind im BSP30- und
   QBSP2-Pfad gemischt; neue IDs sollten explizit 32/64-Bit sein und nicht von
   Host-Pointerbreite abhängen. Die `MODEL_QBSP2`-Pointerkompression auf 32-Bit
   ist ein Warnsignal für künftige ABI-Entscheidungen.
6. **Sichtbarkeit/Streaming:** Das Planziel „Streaming zunächst nur strukturell“
   braucht eine Zell-/Chunk-Grenze; heutige Renderer-/Server-PVIS-Puffer sind
   global (`MAX_MAP_LEAFS`) und `ENGINE_SET_PVS` erwartet ein globales
   Byte-Array. Bei echtem Zellstreaming ist eine API-/Runtime-Anpassung nötig.
7. **HDR-/Lighting-Erweiterungen:** PXED ist bereits versioniert und hat
   Validierungsregeln; ein neues Format sollte diese Chunks entweder
   übernehmen oder klar in eigene Licht-/Materialsektionen überführen, ohne die
   LDR-Fallback-Garantie zu verlieren.
8. **PhysX-Cache:** `cache/maps/<map>.bin` und `cache/*.hull` sind aus BSP-
   Geometrie abgeleitet und werden nur über Zeitstempel invalidiert. Ein neues
   Format braucht einen Format-/Geometrie-Hash im Cache-Schlüssel, sonst bleiben
   veraltete Kollisionsdaten nach Formatwechseln liegen.
9. **Editor-Integration:** HammerTime unterstützt derzeit VMF/JMF/RMF/SMF/MAP,
   aber kein neues Format. Die Provider-Schnittstelle (`IBspSourceProvider`) und
   `Map`-Objektmodell sind erweiterbar; WinForms/Windows-Abhängigkeiten und
   32-Bit-Konfigurationen müssen vor einer gemeinsamen 64-Bit-Only-Release
   bereinigt werden (siehe Editor-Audit).
10. **Testlücke:** Es fehlen automatisierte Negativtests für den Engine-Loader
    (abgeschnittene Lumps, ungültige Offsets, fehlerhafte PXED/BSPX-Container)
    und In-Game-/Renderer-Regressionen. Phase 1 sollte Formatvalidierung und
    Roundtrip-Tests vor der ersten Implementierung festlegen.

## 17. Quellen- und Befehlsnachweis (Kurzindex)

- Engine: `xash3d/engine/common/model.c`, `mod_bmodel.c`,
  `xash3d/common/bspfile.h`, `xash3d/common/com_model.h`,
  `xash3d/engine/server/sv_world.c`, `sv_phys.c`, `sv_game.c`,
  `xash3d/ref/gl/gl_context.c`.
- PrimeXT-Client: `client/cdll_int.cpp`, `client/render/gl_rmain.cpp`,
  `client/render/gl_world_new.cpp`, `gl_lightmap_hdr.cpp`, `gl_world.h`,
  `gl_local.h`, `gl_dlight.cpp`, `gl_shadows.cpp`, `gl_subview.cpp`.
- PrimeXT-Server: `server/physic.cpp`, `server/sv_materials.cpp`,
  `server/world.cpp`, `server/physx/physx_impl.cpp`, `server/game.cpp`.
- Gemeinsam: `game_shared/material.cpp`, `common/bsp_extdata.h`,
  `common/com_model.h`, `common/hdr_vertexlight.h`, Render-Limits in
  `client/render/gl_local.h`/`gl_world.h`.
- Tools: `utils/common/bspfile.h/.cpp`, `utils/pxcsg/*`, `utils/pxbsp/*`,
  `utils/pxvis/*`, `utils/pxrad/*`, `utils/*/CMakeLists.txt`.
- Doku: `documentation/docs/eng/engine_limits.md`,
  `documentation/docs/eng/supported_formats.md`,
  `plans/docs/hdr-lightmaps.md`, `plans/docs/hdr-probes.md`,
  `plans/docs/hdr-vertex-lighting.md`.
- Externe Formatreferenzen (nur zur Namens-/Kollisionsprüfung):
  `http://svn.code.sf.net/p/fteqw/code/trunk/specs/bspx.txt`,
  `https://quakewiki.org/wiki/Quake_BSP_Format`,
  `https://quakewiki.org/wiki/BSP2`.
