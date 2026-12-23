# Phase 1 – Formatvorschlag: PXWM

Stand: 22. Dezember 2026. Begleitdokument zu
`docs/new-map-format/requirements.md`; die Bestandsaufnahme steht in
`docs/new-map-format/audit.md`. Der Entwurf enthält keine Implementierung.
HammerTime ist für diesen Schritt zurückgestellt; das Format bleibt so
spezifiziert, dass ein späterer Editor-Provider ohne Formatänderung angebunden
werden kann.

Bestätigte Entscheidungen (22. Dezember 2026): Name/Magic/Dateiendung
`PXWM`/`.pxwm`; finaler Renderer ist PrimeXT (weitere Renderer-Schnittstellen
später additiv); Chunk-Kompression ist LZ4-Block. Die übrigen Details dieses
Dokuments sind Entwurf und vor Implementierung zu bestätigen.

## 1. Name, Magic und Dateiendung

Der Arbeitsname `BSPX2` wird verworfen. Begründung aus dem Phase-0-Audit:

- `BSPX` ist bereits ein etablierter Erweiterungscontainer (`IDBSPXHEADER`,
  Magic `"BSPX"`), der zusätzliche Lumps an ein bestehendes BSP hängt; er ist
  kein eigenständiges Kartenformat. Die FTEQW-/QuakeWiki-Spezifikation
  beschreibt BSPX genau so.
- `BSP2` ist bereits ein eigenes Magic (`QBSP2_VERSION`) für 32-Bit-erweiterte
  Quake-BSPs; `2PSB`/`P2BSP_VERSION` ist die historische Variante. `BSPX2`
  würde als „BSPX 2“ oder „BSP2 mit BSPX“ missverstanden.
- Die Endung `.pxw` ist ebenfalls bereits belegt (u. a. Starshine Legacy und
  PicoXML-World-Dateien laut öffentlicher Dateiendungsverzeichnisse) und wird
  deshalb nicht verwendet.

**Entschieden (22. Dezember 2026):** **PrimeXT World Map (PXWM)** mit
4-Byte-Magic `"PXWM"` (Little-Endian-Bytes `50 58 57 4D`) und Dateiendung
`.pxwm`. Eine lokale Suche im Checkout und die durchgeführte öffentliche
Websuche ergaben keinen Treffer für `PXWM` als bestehendes Kartenformat;
`.pxw` ist dagegen belegt. Der Name beginnt bewusst nicht mit `BSP`, `IBSP`,
`HLBSP`, `BSPX` oder `2PSB`.

## 2. Variantenvergleich

### Variante A – Einzelne Chunk-Datei mit Zell-Directory

Eine `.pxwm`-Datei enthält Header, Chunk-Directory und alle Chunks. Jeder
Chunk trägt eine `cell_id` (`UINT64_MAX` = global); Zellen sind über ihre
Chunks und einen globalen Zell-Directory-Chunk unabhängig adressierbar. V1
lädt alle Zellen, kann später aber gezielt Chunks einer Zelle lesen.

### Variante B – Manifest plus separate Zellpakete

Ein globales Manifest (`.pxwm`) referenziert separate Zellpakete
(`.pxwmcell` oder ähnlich) mit eigenem Header/Index. Jede Zelle ist eine
eigene Datei/Archiv.

### Variante C – BSP30/PXED-Erweiterung

Neue Daten als zusätzliche PXED-Chunks in BSP30. **Verworfen:** BSP30-Limits
(16-Bit-Indizes, 16-Bit-Clipnodes, globale PVS-/Leaf-Arrays), die
Lump-Validierung und die bestehende Engine-/Renderer-Bindung bleiben erhalten;
das würde die Anforderungen an Zellen, 64-Bit-Offsets und getrennte Kollision
nur teilweise erfüllen und BSP30-Kompatibilität gefährden.

| Kriterium | A: Einzeldatei + Zell-Directory | B: Manifest + separate Zellpakete | C: PXED/BSP30 |
| --- | --- | --- | --- |
| Parser-Komplexität | mittel: ein Header/Directory, ein Offsetraum | höher: mehrere Dateien, Pfadauflösung, Manifest-/Paketvalidierung | hoch: zwei gekoppelte Formate, BSP-Lumps plus neue Chunks |
| Forward-/Backward-Kompatibilität | gut: Feature-/Chunk-Versionierung an einer Stelle | gut, aber Manifest- und Paketversionen müssen synchronisiert werden | schlecht: BSP30-Layout und Laufzeitgrenzen bleiben bindend |
| Streaming | gut: selektives Lesen per Zell-ID/Offset, innerhalb einer Datei | sehr gut für verteilte/teilbare Pakete, aber mehr I/O- und Pfadfälle | schlecht: globale BSP-Strukturen müssen mitgeladen werden |
| Tooling/Verteilung | einfach: eine Datei, atomare Aktualisierung | komplexer: Paketsuche, fehlende/veraltete Pakete, Pfadregeln | einfach für bestehende Tools, aber neue Daten nur als Sondercontainer |
| Fehlerrobustheit | gut: zentrale Validierung aller Bereiche | zusätzliche Fehlerklassen (Manifest/Paket-Mismatch, fehlende Datei) | Validierung müsste zwei Formate und ihre Kopplung absichern |
| Netzwerk-/Servernutzung | gut für V1 und lokales Streaming; Zellpayload bleibt separat adressierbar | gut für spätere Übertragung einzelner Zellpakete | ungeeignet für große Welten |
| Patchbarkeit/Teilupdates | mittel: Chunks können ersetzt werden; Datei bleibt eine Einheit | sehr gut für Teilupdates einzelner Zellen | begrenzt |
| Migration | BSP30 bleibt unverändert daneben; neuer Loader/Backend | wie A, zusätzlich Paketmanagement | riskant für Legacy-Loader und Tools |

**Empfehlung: Variante A, mit zellorientierter Chunk-Struktur.** Sie erfüllt
die V1-Anforderungen mit deutlich geringerer Komplexität und Distribution als
B. Die Zellpayload-Struktur (Zell-ID, Bounds, lokale Chunks) wird so definiert,
dass eine spätere externe Paketierung oder ein Streaming-Manifest dieselben
Zellchunks referenzieren kann, ohne die Datenstruktur zu ändern. Die
verbindliche Entscheidung steht in `adr_001_cells_and_container.md`.

## 3. Dateiaufbau (Entwurf)

```text
+------------------------------------------------------------+
| Header (64 Bytes, little-endian, explizit serialisiert)     |
+------------------------------------------------------------+
| Chunk-Directory (chunk_count × 48 Bytes, typisiert)        |
+------------------------------------------------------------+
| Padding auf 16-Byte-Grenze                                  |
+------------------------------------------------------------+
| Chunk 0 (global oder cell_id)  ... 16-Byte-aligned          |
| Chunk 1 ...                                                |
| ...                                                        |
+------------------------------------------------------------+
```

- Es werden **keine nativen C-Structs** direkt in die Datei geschrieben oder
  daraus gelesen; jedes Feld wird mit fester Breite und Endianness kodiert.
- Header und Directory liegen am Dateianfang; Chunk-Offsets sind absolut vom
  Dateianfang, 16-Byte-aligned. Directory/Chunks dürfen nicht überlappen und
  müssen innerhalb `file_size` liegen; Paddingbytes sind reserviert/zero.
- Alle Größen-/Offsetfelder sind `uint64`; alle Zählwerte sind `uint32`, sofern
  nicht anders angegeben, und werden vor Allocation/Multiplikation validiert.

### 3.1 Header (Vorschlag V1)

| Offset | Größe | Feld | Bedeutung / Prüfung |
| ---: | ---: | --- | --- |
| 0 | 4 | `magic` | ASCII `PXWM` (`50 58 57 4D`) |
| 4 | 2 | `version_major` | 1 für V1; inkompatible Major-Versionen ablehnen |
| 6 | 2 | `version_minor` | 0 für V1; additive Minor-Erweiterungen |
| 8 | 4 | `header_size` | 64; größere Header nur über bekannte Major-/Minor-Policy |
| 12 | 4 | `header_flags` | Bit 0 = little-endian (V1: gesetzt); andere Bits = 0 |
| 16 | 8 | `file_size` | exakte Dateigröße in Bytes |
| 24 | 8 | `chunk_dir_offset` | Offset der Directory; mindestens `header_size` |
| 32 | 4 | `chunk_count` | Anzahl der Directory-Einträge; begrenzt validieren |
| 36 | 2 | `chunk_dir_entry_size` | 48 (V1) |
| 38 | 2 | `reserved0` | 0 |
| 40 | 8 | `features_required` | Feature-Bitmaske; unbekannte Bits → Fehler |
| 48 | 8 | `features_optional` | Feature-Bitmaske; unbekannte Bits dürfen ignoriert werden |
| 56 | 4 | `header_crc32` | CRC32 über Header-Bytes 0..55 (Feld ausgenommen) |
| 60 | 4 | `reserved1` | 0 |

### 3.2 Chunk-Directory-Eintrag (Vorschlag V1, 48 Bytes)

| Offset | Größe | Feld | Bedeutung / Prüfung |
| ---: | ---: | --- | --- |
| 0 | 4 | `chunk_type` | 4-Byte-Typkennung (Tabelle unten) |
| 4 | 2 | `flags` | Bit 0 = required; Bits 1..2 = Kompressionsverfahren (0 = unkomprimiert, 1 = LZ4-Block, 2/3 reserviert); Bits 3..15 = 0 |
| 6 | 1 | `version_major` | Chunk-Major-Version; unbekannt/erforderlich → Fehler |
| 7 | 1 | `version_minor` | Chunk-Minor-Version; additive Erweiterungen |
| 8 | 8 | `cell_id` | `UINT64_MAX` = global, sonst stabile Zell-ID (≥ 1) |
| 16 | 8 | `offset` | 16-Byte-aligned, absolut; kein Überlauf |
| 24 | 8 | `stored_size` | tatsächlich gespeicherte Nutzlast in Bytes |
| 32 | 8 | `uncompressed_size` | Größe nach Dekompression (ohne Kompression identisch) |
| 40 | 4 | `payload_crc32` | CRC32 über die unkomprimierte Nutzlast |
| 44 | 4 | `reserved0` | 0 |

Regeln:

- Unbekannter `chunk_type` mit `required`-Flag oder unbekanntes erforderliches
  Feature → Ladefehler mit Typ/Offset. Unbekannter optionaler Typ wird anhand
  `stored_size` übersprungen.
- `stored_size == 0` ist nur für bekannte leere optionale Chunks zulässig;
  `uncompressed_size` wird vor der Allocation gegen die deklarierte
  V1-Obergrenze geprüft.
- Kompression: V1 verwendet ausschließlich **LZ4-Blockformat** (Codec 1; kein
  LZ4-Frame). `stored_size` ist die Länge des komprimierten Blocks,
  `uncompressed_size` die exakte erwartete Zielgröße, `payload_crc32` gilt
  über die unkomprimierte Nutzlast. Unbekannte/reservierte Codec-Werte werden
  abgelehnt; Chunk-Flags mit gesetzten reservierten Bits sind ungültig.
  Der Writer speichert einen Chunk nur dann komprimiert, wenn
  `stored_size < uncompressed_size`; sonst bleibt Codec 0. Nutzt mindestens
  ein erforderlicher Chunk LZ4, muss `FEATURE_COMPRESSION_LZ4` in
  `features_required` gesetzt und beim Laden geprüft werden; bei ausschließlich
  optionalen LZ4-Chunks genügt `features_optional`. Details zur Dekodierung
  stehen in Abschnitt 11.
- Chunks werden nach Typ/Version/`cell_id` indexiert; die Directory-Reihenfolge
  ist für die Semantik irrelevant. Doppelte Typen für dieselbe Zelle sind nur
  erlaubt, wenn der Typ dies ausdrücklich definiert (z. B. mehrere
  Material-/Geometriegruppen); der Loader validiert die zulässige Kardinalität.

## 4. Feature-Flags und Chunk-Typen

### 4.1 Feature-Bits (V1-Vorschlag)

| Bit | Name | Bedeutung |
| --- | --- | --- |
| 0 | `FEATURE_CELLS` | Zellstruktur vorhanden (V1-Basis; erforderlich) |
| 1 | `FEATURE_MESH` | Triangle-Mesh-Rendergeometrie |
| 2 | `FEATURE_SEPARATE_COLLISION` | Kollisionsdaten unabhängig von Renderdaten |
| 3 | `FEATURE_CURVE_SOURCE` | optionale Kurven-/Patch-Kontrollstruktur zusätzlich zum Mesh |
| 4 | `FEATURE_LIGHTMAP_LDR` | LDR-Lightmaps vorhanden |
| 5 | `FEATURE_LIGHTMAP_HDR` | optionale HDR-Lightmaps (RGB16F) |
| 6 | `FEATURE_LIGHT_PROBES` | optionale SH-/Probe-Lichtdaten |
| 7 | `FEATURE_VISIBILITY_CELLS` | optionale Zell-Sichtbarkeit |
| 8 | `FEATURE_COMPRESSION_LZ4` | mindestens ein erforderlicher Chunk nutzt LZ4-Block |
| 9..63 | reserviert | erforderliche unbekannte Bits → Fehler; optionale unbekannte → ignorieren |

Ein Bit in `features_required` bedeutet: Kann der Leser das Feature nicht,
muss er die Datei ablehnen. Ein Bit in `features_optional` bedeutet: Der Leser
darf die zugehörigen optionalen Chunks überspringen. Der Writer setzt nur
Features, die tatsächlich verwendet werden; `FEATURE_CELLS` ist in V1 immer
erforderlich.

### 4.2 Chunk-Typen (V1-Vorschlag)

Die folgenden 4-Byte-Kennungen sind mit dem Prototyp in
`common/worldformat/pxwm.h` festgeschrieben (`FourCC` little-endian).

| Typ | Gültigkeit | Pflicht V1 | Inhalt |
| --- | --- | --- | --- |
| `INFO` | global | ja | Einheit, Welt-Bounds, Zellraster (`cell_size`, `grid_origin`), Generator-/Build-Strings, Content-/Format-Optionen; keine zell-lokalen Daten |
| `STRS` | global | ja | UTF-8-Stringtabelle (längenpräfixiert, indiziert); alle String-Referenzen verweisen hierher |
| `MATL` | global | ja | Materialtabelle: stabile ID, Name/Pfad, Shader-/Oberflächenflags, UV-/Texturbezug, Kollisions-/Content-Metadaten, optionale Erweiterungen |
| `ENTS` | global | ja | Entity-Tabelle: stabile ID, Classname/String-Refs, Transform (`double`), globale/zellbezogene Zuordnung, Geometry-/Collision-Referenzen |
| `CELL` | global | ja | Zell-Directory: ID, Ursprung (`int64`), lokale Bounds (`float32`), Flags, optionale Nachbar-IDs/Übergänge, optionale Namen/String-Refs |
| `GEOM` | pro Zelle | ja (wenn Zellgeometrie) | Render-Meshgruppen: Vertex-/Indexarrays, Submeshes, Material-IDs, Bounds, Owner-Entity-/Quell-ID |
| `COLL` | pro Zelle | ja (wenn Zellkollision) | Kollisionskörper: konvexe Hulls und/oder Triangle-Meshes, Content-/Material-/Surface-Flags, Owner-ID, Bounds |
| `LMAP` | pro Zelle | optional/erforderlich bei `FEATURE_LIGHTMAP_*` | Lightmap-Seiten (LDR RGB8 oder HDR RGB16F), Seiten-Metadaten, Surface-/Submesh-Bindings, Style-/UV-Daten |
| `WLGT` | pro Zelle oder global | optional | Statische Weltlichter: Typ, lokale/globale Position, Farbe, Intensität, Reichweite, Schatten-/Style-Metadaten |
| `LPRB` | pro Zelle oder global | optional | Lichtproben (z. B. SH9) und räumliche Zuordnung |
| `VISI` | global (Zellmatrix) | optional | Zell-Sichtbarkeitsmatrix oder Zell-Portalkanten; fehlt sie, gilt „alle Zellen potenziell sichtbar“ |
| `PATC` | pro Zelle/global | optional | Quell-Kontrollstrukturen für Kurven/Patches (Kontrollpunkte, Typ, Tessellierungstoleranz, Material-/UV-Zuordnung); Render-Mesh ist die kanonische V1-Darstellung |
| `ASET` | global | optional | Asset-Manifest: Pfade, erwartete Größen/Hashes, Diagnose; keine eingebetteten Texturen in V1 |

Alle Payloads sind in sich versionierte, explizit little-endian kodierte
Strukturen. Unbekannte optionale Chunks werden übersprungen; erforderliche
unbekannte Typen/Versionen werden abgelehnt.

## 5. Zellen, Aufteilung und Streaming

### 5.1 Zellmetadaten

- Zell-IDs sind `uint64` ≥ 1, global eindeutig und stabil über Compilerläufe.
  Vorschlag: deterministisch aus den drei Rasterindizes gepackte 63-Bit-ID mit
  21 Bit je Achse (Details/Bias in `open_point_proposals.md`, Abschnitt 1.2),
  unabhängig von der Directory-Reihenfolge; `0` und `UINT64_MAX` bleiben
  reserviert (`UINT64_MAX` = global).
- Jede Zelle hat einen ganzzahligen Ursprung `origin[3]: int64` in
  Karten-Einheiten und explizite lokale Bounds (`float32[6]`, endlich,
  `min <= max`). Geometrie-/Kollisionskoordinaten sind relativ zu diesem
  Ursprung.
- `INFO` definiert das für den Compiler verwendete Zellraster
  (`cell_size`, `grid_origin`). Der V1-Vorschlag ist ein uniformes Raster mit
  `cell_size = 4096` Einheiten (Potenz von zwei, 1024..32768); die konkrete
  Größe ist im ADR als konfigurierbar/zu bestätigen markiert, die Begründung
  steht in `open_point_proposals.md`. Der Loader verlässt sich auf die
  expliziten `CELL`-Bounds, nicht auf eine hartkodierte Rasterformel.
- Zellen ohne Geometrie/Kollision können weggelassen werden; die Directory
  enthält nur vorhandene Zellen. Nachbarschaftslisten sind optional und dürfen
  fehlen; ein späteres Streaming kann Nachbarn aus Bounds/Portalen oder einem
  optionalen Chunk ableiten.

### 5.2 Aufteilung an Zellgrenzen

- Der Compiler teilt Render-Dreiecke und Kollisionskörper der **statischen
  Welt** (`owner_id = 0`) deterministisch an Zellgrenzen (V1: uniformes
  Raster). Geteilte Teile erhalten eine gemeinsame Quell-/Brush-/Entity-Referenz
  in den Metadaten, damit Diagnose, Kollision und spätere Bearbeitung
  nachvollziehbar bleiben.
- Kurven/Patches werden vor der Aufteilung tesselliert; die optionale
  Kontrollstruktur bleibt quellbezogen und wird nicht als Laufzeitabhängigkeit
  vorausgesetzt.
- Render-Dreiecke und Kollisionskörper der **statischen Welt** (`owner_id = 0`)
  werden so geteilt, dass jeder Teil innerhalb seiner Zelle liegt und die
  Vereinigung der Teile die ursprüngliche Form an der Grenze abdeckt. Details
  des Clipping-Algorithmus (inkl. numerischer Toleranzen) gehören in den
  Compiler-Implementierungsplan; der Validator prüft Bounds und offensichtliche
  Lücken/Degenerate.
- Entities werden nicht zerschnitten: Sie bleiben globale Datensätze mit
  explizitem `scope`/optionaler Zellzuordnung. Brush-Entities (`owner_id != 0`)
  behalten ihre Geometrie/Kollision als intaktes Objekt (global/ankerzell-
  bezogen), damit bewegte Brush-Entities nicht auseinanderfallen; Details in
  `open_point_proposals.md`, Abschnitt 1.4.

### 5.3 V1-Laden und spätere Streaming-Stufe

V1 liest Header + Directory, validiert globale Chunks und lädt anschließend
alle Zellen vollständig in das Weltmodell. Die Directory erlaubt bereits das
selektive Lesen der Chunks einer Zelle (`cell_id`-Filter), ohne globale Daten
zu duplizieren. Späteres Nachladen/Entladen kann daher auf derselben
Zellpayload-Struktur aufsetzen; das Format enthält in V1 keine
Streaming-Policy (Budget, Vorladeabstand, Eviction) und keine Abhängigkeit von
einem bestimmten Dateisystem.

## 6. Koordinaten, Präzision und Grenzen

### 6.1 Entscheidung

- **Render-/Kollisionsgeometrie:** lokale `float32`-Koordinaten relativ zum
  ganzzahligen Zellursprung (`int64` in Karten-Einheiten). Der Zellursprung
  wird nicht als Float gespeichert.
- **Globale Entities:** `double` (IEEE-754 little-endian) für Weltpositionen;
  zell-lokale Entities können zusätzlich lokale Koordinaten tragen, müssen aber
  auf dieselbe Weltposition abbildbar sein.
- **Weltgrenze V1:** Der Validator prüft eine explizite V1-Grenze von
  `|Weltkoordinate| <= 1.048.576` Einheiten (±2^20) je Achse und endliche
  Werte; das sind 32× die BSP30-Weltgrenze von ±32768. Die Dateifelder
  (`int64`/`double`) sind nicht auf diese V1-Laufzeitgrenze beschränkt; eine
  spätere Erhöhung ist ein Versions-/Runtime-Thema, keine stille Annahme.
- **Lokale Präzision:** Bei `cell_size = 4096` bleibt genügend Float32-
  Mantisse für sub-unitgenaue Geometrie (Auflösung etwa 0.0005 Einheiten am
  Zellrand); der Compiler prüft, dass lokale Koordinaten innerhalb der
  Zell-Bounds und endlich sind.
- **Renderer:** GPU-Koordinaten werden zell-lokal bzw. kamera-relativ
  gebildet; es gibt keine Rundung großer Weltkoordinaten auf Float32 vor der
  Zelltransformation. Die bestehende `vec3_t`-/OpenGL-Pipeline bleibt für
  BSP30 unverändert; der PXWM-Adapter transformiert in die Renderer-Pipeline.
- **Kollision/PhysX:** Statische Kollision wird pro Zelle/zell-lokal
  gespeichert und abgefragt. PhysX erhält zell-lokale Meshes/Shapes oder eine
  klar dokumentierte Verschiebung; der heutige `PxBounds3`-Sanity-Bereich
  (±32768 in `InitPhysic`) darf nicht stillschweigend überschritten werden.
  Traces über Zellgrenzen werden im Engine-Adapter zusammengeführt.
- **Netzwerk/Entities:** Die bestehende Netzwerk-API ist nicht automatisch für
  beliebig weit entfernte dynamische Entities geeignet. V1 dokumentiert und
  validiert die unterstützte Entity-Koordinate; eine spätere Protokoll-/
  Origin-Rebasing-Erweiterung ist ein eigener Arbeitspunkt (siehe
  `requirements.md`, REQ-ENT-005). Es findet kein stilles Clamping statt.

### 6.2 V1-Limits (Vorschlag, vor Implementierung zu bestätigen)

| Bereich | Vorschlag |
| --- | --- |
| Dateigröße | `uint64`; Validator begrenzt auf adressierbaren/konfigurierten Speicher |
| Chunk-Anzahl | `uint32` im Header; Directory-Größe vor Allocation geprüft |
| Chunk-Nutzlast | 64-Bit-Größen; V1-Allocation-Limit pro Chunk (z. B. 256 MiB) konfigurierbar/zu bestätigen |
| Mesh-Indizes | 32-Bit-`uint32`; Vertex-/Indexanzahl pro Chunk validiert |
| Zellen | `uint64`-IDs, `uint32`-Anzahl pro Datei; V1-Praxisfall klein, Stress-Test prüft Grenzen |
| Entities/Materialien/Strings | 32-Bit-Indizes; 32-Bit-Anzahlen mit definierten Obergrenzen |
| Weltkoordinate V1 | ±1.048.576 Einheiten (±2^20) je Achse |
| Zellraster V1 | uniform, Vorschlag `4096` Einheiten (1024..32768, Potenz von zwei); im ADR festzulegen |

## 7. Geometrie, Kollision, Material und Licht

### 7.1 Rendergeometrie

Ein `GEOM`-Chunk einer Zelle enthält eine oder mehrere Mesh-Gruppen:

- Vertex-Arrays: lokale Position (`f32[3]`), Normale (`f32[3]`), optional
  Tangente (`f32[4]` inkl. Handedness), UV0 (`f32[2]`), optional UV1;
- Index-Array (`u32`) mit Dreiecken;
- Submesh-Bereiche: `material_id`, Indexbereich, Bounds, optional
  Lightmap-/Licht-Binding;
- Quell-/Owner-ID (Welt, Brush-Entity, Mesh-Objekt), optional
  Quellmetadaten-Index;
- explizite Bounds und Prüfsumme/Validierung der Indizes.

Brushes werden vom Compiler in diese Mesh-Gruppen überführt. Kurven/Patches
werden deterministisch tesselliert und als Mesh gespeichert; ein optionaler
`PATC`-Chunk kann Kontrollpunkte, Typ, Tessellierungstoleranz und
Materialzuordnung für Editor/Validierung erhalten. Der Renderer darf sich für
V1 auf die tessellierten Meshes verlassen.

### 7.2 Kollisionsgeometrie

`COLL`-Chunks sind vollständig von `GEOM` getrennt:

- **Konvexe Hull:** lokale Vertices, Ebenen/Indizes (oder äquivalente
  Half-Space-/Hull-Repräsentation), Content-/Material-/Surface-Flags,
  Owner-ID, Bounds.
- **Triangle-Mesh:** lokale Vertices, Indizes, Flags, Owner-ID, Bounds;
  optional Material-/Surface-Zuordnung pro Dreieck/Submesh.
- Der Loader benötigt keine PhysX-Bibliothek. Der Engine-Adapter kann Hulls
  direkt für Hull-Tracing nutzen oder in PhysX-Convex-/Triangle-Shapes
  überführen.
- Getrennte Collision erlaubt niedrigere Auflösung, unsichtbare
  Barrieren/Trigger-Volumen und unabhängige Optimierung, ohne Render-Flags zu
  missbrauchen.

### 7.3 Materialien

`MATL` ist eine globale Tabelle mit stabilen IDs. Jeder Eintrag enthält
mindestens:

- String-Referenz auf logischen Namen/Pfad (case-insensitive Auflösung wie im
  Projekt üblich; der Writer erhält die Schreibweise),
- Material-/Shader-Kennung und Oberflächenflags (Transparenz, Fullbright,
  Zwei-Seiten, Flüssigkeit, Specular/Bump/Luma usw. als versionierte Bitfelder),
- Referenzen auf Textur-Assets (Basisfarbe, optional Normal/Gloss/Height/Luma),
- Kollisions-/Content-Metadaten, soweit sie nicht direkt im `COLL`-Chunk
  stehen.

V1 bettet keine Texturen ein; `ASET` kann Pfade/Größen/Hashes für
Diagnose/Streaming-Manifeste enthalten. Material-IDs werden von `GEOM`,
`COLL`, `PATC` und Entities referenziert und beim Laden validiert.

### 7.4 Licht

- `LMAP` pro Zelle enthält Lightmap-Seiten (Breite/Höhe, Format LDR RGB8 oder
  optional HDR RGB16F, Daten, Prüfsumme) und Bindings von Submeshes auf
  UV-Atlas/Bereiche. V1-LDR ist der Fallback; HDR ist ein optionales Feature.
- `WLGT` speichert statische Weltlichter (Typ, Position lokal/global, Farbe,
  Intensität, Reichweite, Style-/Schattenmetadaten); dynamische Lichtquellen
  können als Entities (z. B. `light`/`env_dynlight`-kompatible Key-Values)
  gespeichert und/oder über `WLGT`/Entity-Metadaten referenziert werden.
- `LPRB` ist optional für SH-Proben/Lichtproben; `VISI` optional für
  Zell-Sichtbarkeit.
- Ohne `LMAP`/HDR bleibt die Geometrie mit Material-Farb-/Fullbright-/
  Ambient-Fallback renderbar; der Zustand wird im Validator/Dump gemeldet.
- Die bestehenden PrimeXT-HDR-Formate (`HLMP`/`HPRB`/`HVLT` in PXED) sind
  BSP30-Erweiterungen. PXWM definiert eigene, versionierte Lichtchunks; eine
  spätere Wiederverwendung von Algorithmen ist möglich, aber keine
  Formatabhängigkeit.

## 8. Entities und Netzwerk (V1-Rahmen)

- `ENTS` ist die globale Entity-Tabelle; jede Entity hat eine stabile
  `entity_id`, Classname (String-Ref), Key-/Value-Paare (String-Refs),
  Weltkoordinaten als `double`, optionale Winkel/Flags, einen expliziten
  `scope` (`GLOBAL` oder `CELL`), bei `CELL` eine `cell_id`, und optionale
  Referenzen auf Render-/Kollisions-Owner-IDs. Weltspawn (`worldspawn`) ist
  Entity 0 bzw. eine reservierte ID; die genaue Numerierung wird im
  Format-Header fixiert.
- Zell-lokale Geometrie/Kollision trägt `owner_id` (Entity- oder Brush-ID);
  globale und zell-lokale Entities bleiben über ihre IDs auffindbar. V1 lädt
  alle Entities unabhängig von der Zelle.
- Die Laufzeit bildet PXWM-Entities auf die bestehenden Engine-Edicts/
  Key-Value-Schnittstellen ab. Bestehende Spiel-Entities und FGD-Felder bleiben
  nutzbar; neue Formatfelder werden als zusätzliche/optionale Key-Values oder
  strukturierte Entity-Daten abgebildet.
- Die Netzwerkkoordinate ist ein bekanntes Limit des bestehenden Protokolls.
  V1-Format und Servermodell speichern präzise Weltkoordinaten; die
  Netzwerkabbildung wird explizit getestet/dokumentiert. Eine spätere
  Protokollerweiterung oder ein synchronisiertes Origin-Rebasing ist nicht
  Teil des ersten Prototyps, aber als Schnittstelle vorgesehen.

## 9. Engine-Integration und gemeinsames Weltmodell

### 9.1 Formatkern

Umsetzung (Phase-2-Prototyp, Stand 22. Dezember 2026):

- `common/worldformat/pxwm.h` und `pxwm.cpp` (über den `common/`-Symlink in
  `xash3d/common/worldformat/`): C++17-Formatkern mit Magic-/Feature-/Chunk-
  Definitionen, expliziten Little-Endian-Lese-/Schreibprimitiven, LZ4-Block-
  adapter, Parser/Validator, Writer sowie Zell-Clipping-, Bézier- und
  Trace-Hilfsfunktionen. Keine Engine-Mathematik oder Plattform-Header; von
  Engine und Tools nutzbar; der Kern wird mit `-fno-exceptions` gebaut und getestet.
- Ein formatspezifischer Parser/Validator (`pxwm::ParseBytes`/`ParseFile`)
  liest Header, Directory und Chunks in ein **formatneutrales `pxwm::World`**:
  - globale Daten: Materials, Entities, Strings, Welt-Bounds, Zell-Directory;
  - Zellen: ID, Ursprung, Bounds, Render-Meshes, Collider, optionale
    Lichtdaten, optionale Sichtbarkeit;
  - keine Bindung an `dheader_t`/`dface_t`/`msurface_t`-Layouts.

BSP30 bleibt zunächst in seinem bestehenden `model_t`/Lump-Pfad. Eine
Übergangsschicht (`bsp30 → world_model` oder `world_model`-View) wird nur für
gemeinsame Konsumenten eingeführt, soweit dies ohne Bruch möglich ist; die
vollständige Migration von BSP30-Render-/Kollisionspfaden ist nicht
Voraussetzung für den ersten PXWM-Prototyp.

### 9.2 Dispatcher und Renderer/Server

- `Mod_LoadModel` erkennt `PXWM` additiv anhand der Magic und wählt den neuen
  Loader; der BSP30-Zweig bleibt unverändert. Der Loader validiert zuerst die
  gesamte Datei bzw. alle angeforderten Zellen.
- Der PrimeXT-Client-Renderer erhält einen neuen, additiven Pfad für
  `world_model_t` (Meshes/Materialien/Licht/Zellen) über die bestehenden
  C-API-Tabellen (`client/render_api`). Bestehende `HUD_ProcessModelData`-/
  `Mod_LoadWorld`-BSP30-Pfade bleiben unangetastet; für PXWM wird nicht der
  Roh-BSP-Parser wiederverwendet.
- Der PrimeXT-Server erhält einen neuen Material-/Kollisionsadapter für
  `world_model_t`; statische Kollision kommt aus `COLL`-Chunks, nicht aus
  gerenderten Surfaces oder PhysX-Caches. Der PhysX-Adapter kann Hulls/Meshes
  in zell-lokalen Koordinaten nutzen; Cache-Schlüssel enthalten Format-/
  Geometrie-Hash.
- Der finale Renderer für PXWM ist **PrimeXT**. Andere Renderer werden für
  PXWM ausdrücklich abgelehnt, solange sie keinen Adapter haben (keine stille
  BSP30-Fallbackdarstellung). Zusätzliche Renderer-/Schnittstellen können
  später additiv ergänzt werden; sie sind nicht Teil der V1-Abnahme.
- V1-Prototypumfang: ein minimaler PXWM-Loader + Validator, ein
  Render-Adapter für die Testkarte, ein Kollisionsadapter (Engine-Hull und/oder
  PhysX) und mindestens ein Server-/Client-Testpfad. Kein Vollumbau des
  Renderers und keine Streaming-/Eviction-Engine in Phase 2.

## 10. Compiler-Schnittstelle und CLI

### 10.1 Gemeinsame Stufen und Backends

Der bestehende Compiler bleibt die Eingabe-/Aufbereitungsbasis:

- `.map`-Parsing, Entity-Aufbereitung, Material-/Texturbezüge und
  Brush-/Patch-Verarbeitung werden als gemeinsame Stufen genutzt.
- Für BSP30 bleibt der bestehende BSP-Lump-/Backend-Pfad unverändert.
- Für PXWM entsteht ein eigenes Output-Backend mit Zellpartitionierung,
  Meshing/Tessellierung, getrennten Collider-Chunks und eigener
  Serialisierung. Neue Stufen dürfen nicht heimlich `d*`-BSP-Arrays als
  Zwischenformat verwenden.

Vorgeschlagener Ablauf für PXWM (jede Stufe arbeitet auf der `.pxwm`-Datei,
liest und erhält unbekannte optionale Chunks, aktualisiert nur ihre
Zuständigkeit):

| Stufe | BSP30 (unverändert) | PXWM-Aufgabe |
| --- | --- | --- |
| `pxcsg` | CSG → BSP30-Zwischenstand | Map/Entities/Materialien lesen, CSG/Brushes/Patches tessellieren, globale Chunks + provisorische Render-/Kollisionsgeometrie in `.pxwm` schreiben |
| `pxbsp` | BSP-Baum, Faces/Leafs/Clipnodes | Zellpartitionierung/Bounds prüfen, Geometrie/Kollision an Zellgrenzen deterministisch aufteilen, `CELL`/`GEOM`/`COLL` finalisieren |
| `pxvis` | BSP30-PVS/PHS; PXWM-Prototyp | Bei `.pxwm`-Eingabe wird die optionale globale `VISI`-Liste geschrieben. Aktuell ist das ein **konservativer All-visible-Fallback** (jede Zelle listet alle Zellen), weil die frühere 27-Punkt-Line-of-Sight-Probe in großen Zellen durch Wände/Portalnähe unter-schätzte; ohne `VISI` bleibt „alle Zellen sichtbar“ gültig; BSP30-PVS bleibt eigener Pfad |
| `pxrad` | BSP30-Lighting/Deluxemaps/HDR-PXED; PXWM-Prototyp | Bei `.pxwm`-Eingabe werden WLGT aus Light-Entities, SH9-Proben (`LPRB`, eine Probe je Zelle) und `LMAP`-Seiten (32×32-RGB8 je Zelle/Material; mit `-hdr` RGB16F) erzeugt und die Datei unter Erhalt von `GEOM`/`COLL`/`PATC`/`VISI`/`ASET` neu geschrieben; Radiosity und Per-Pixel-Atlas-Packing sind noch offen |

### 10.2 CLI

- **Umgesetzte Schalter (Phase-2-Prototyp):**
  - `pxcsg -format=<bsp30|pxwm>` bzw. `pxcsg -format bsp30|pxwm`;
    Default `bsp30`. Bei `pxwm` wird direkt `<basis>.pxwm` aus allen
    CSG-Faces geschrieben (Welt + Brush-Entities, `model=*N` und
    `pxwm_mins/maxs` in `ENTS`, `GEOM`/`COLL`/`PATC`/`WLGT`/`ASET`); die
    `.bsp` bleibt unangetastet.
  - `pxbsp -format=<bsp30|pxwm>` bzw. `pxbsp -format bsp30|pxwm`;
    konvertiert den fertigen BSP30-Zwischenstand in `.pxwm` (Default bleibt
    `bsp30`).
  - `pxvis <input>` und `pxrad <input>` erkennen `.pxwm` an der Datei/Magic
    automatisch (kein eigenes `-format`); `pxvis` schreibt `VISI`, `pxrad`
    schreibt `WLGT`/`LPRB`/`LMAP`.
  - `pxrad -hdr` erzeugt HDR-`LMAP` (RGB16F); `-onlylights` erhält vorhandene
    HDR-Chunks, `-nohdrprobes` deaktiviert nur `LPRB`.
  - Diagnose: `pxwmdump <map.pxwm>` validiert/dumpt, `pxwmrun <map.pxwm>`
    rendert/tract headless.
- Unbekannter Formatwert oder falsche Magic: Fehlermeldung, Exitcode != 0.
- Bei `pxwm`: Ausgabedatei `<basis>.pxwm`; eine bestehende `.bsp` wird nicht
  überschrieben. Bei BSP30 bleibt `<basis>.bsp`.
- Jede Stufe prüft die Magic der Eingabe und bricht bei falschem Format ab.
  PXWM-spezifische Optionen (z. B. Zellen, getrennte Collision) führen bei
  `bsp30` zu einem klaren Fehler; Legacy-Maps bleiben unverändert.
- Die bestehenden `px*`-Buildoptionen (`COMPATIBILITY_TYPE`, Threads, Logs)
  bleiben erhalten; PXWM darf nicht von GoldSrc-Kompatibilitätsdefines
  abhängen, die BSP30-Layout/Semantik voraussetzen.

## 11. Validierung, Kompression und Diagnose

- Der Validator implementiert dieselben Header-/Directory-/Chunk-Regeln wie
  der Loader und meldet: Magic/Version, Feature-Bits, Chunk-Typ/Version,
  Zell-ID/Bounds, Offsets/Überlappungen, Größen, CRC, Indexbereiche, Strings,
  Floats, Material-/Entity-Referenzen und optionale Chunk-Überspringung.
- Jeder Chunk ist einzeln prüfbar. **Kompression ist in V1 LZ4-Blockformat**
  (Codec 1 gemäß Chunk-Flags); LZ4-Frame-Format wird nicht verwendet. Der
  Kompressor schreibt die reine LZ4-Block-Nutzlast; `uncompressed_size` enthält
  die exakte Zielgröße, `stored_size` die Blocklänge. Vor der Allocation wird
  die Zielgröße gegen das V1-Budget geprüft; nach der Dekodierung müssen die
  Rückgabe exakt `uncompressed_size` entsprechen und `payload_crc32` passen.
  Der Decoder läuft mit fest begrenztem Zielpuffer (`LZ4_decompress_safe` oder
  äquivalent) und bricht bei Überlauf/Fehler ab. Der Writer speichert nur dann
  komprimiert, wenn `stored_size < uncompressed_size`. LZ4-HC ist für V1 nicht
  erforderlich; Writer und Reader pinnen dieselbe LZ4-Bibliotheksversion, und
  Golden-Tests vergleichen die dekomprimierte Nutzlast (nicht zwingend die
  komprimierten Bytes über Bibliotheksversionen hinweg).
- LZ4-Abhängigkeit: explizite, gepinnte Bibliothek (z. B. vcpkg-Port `lz4`,
  BSD-2-Clause) in der Tool-/Engine-Toolchain. Das in Tracy enthaltene
  `tracy_lz4.*` ist eine Tracy-interne Kopie und darf nicht die einzige
  Decoderquelle sein; die LZ4-Lizenz/Attribution muss in die
  Third-Party-Notices aufgenommen werden.
- Ein Diagnose-/Dump-Modus zeigt Formatversion/Features, Chunks mit Offset/
  Größe/CRC/Codec, Zellen mit Ursprung/Bounds, Materialien, Entity-Anzahl,
  Collider-/Mesh-Statistiken, Licht-/Visibility-Zustand und Warnungen
  (z. B. fehlende Assets, unlit, unbekannte optionale Chunks).
- Die Parser-/Validator-Bibliothek wird mit asymmetrischen Negativtests und
  Fuzzing geprüft; Engine und Tools verwenden dieselbe Kernlogik bzw.
  abgeglichene Golden-Tests.

## 12. Offene Entscheidungen und Arbeitspakete

### 12.1 Bestätigt (22. Dezember 2026)

- **Name/Magic/Endung:** `PXWM`, Magic `PXWM`, Dateiendung `.pxwm`.
- **Finaler Renderer:** PrimeXT; weitere Renderer-/Schnittstellen später
  additiv, ausdrücklich nicht Teil der V1-Abnahme.
- **Kompression:** LZ4-Blockformat je Chunk (kein LZ4-Frame).

### 12.2 Verbleibende offene Punkte

Konkrete Umsetzungsvorschläge: `open_point_proposals.md`.

1. **Zellraster:** Vorschlag `4096` Einheiten, uniform und konfigurierbar;
   Bestätigung der V1-Grenze und der Clipping-/Aufteilungsregeln.
2. **Netzwerk/Entity-Präzision:** Bestätigung, dass V1 dynamische Entities im
   bestehenden Protokollbereich hält und große Koordinaten für statische Welt
   unterstützt; zell-lokale Netzwerkkoordinate als Protokollerweiterung ist in
   `open_point_proposals.md` vorgeschlagen.
3. **LZ4-Umsetzung:** Dependency-Einbindung (z. B. vcpkg-Port `lz4` in
   Tool-/Engine-Toolchain), Kompressionslevel, Mindestgröße und
   Determinismus-/Golden-Teststrategie; der Codec selbst ist auf LZ4-Block
   festgelegt.
4. **Kurventypen:** V1 akzeptiert tensor-product Bézier-Patches (primär
   3×3/4×4); Umfang vor Compiler-Implementierung festlegen.
5. **Lizenz:** Root-`LICENSE`/Third-Party-Notices, Legacy-Valve-Hinweise und
   LZ4-Attribution (BSD-2-Clause) klären (Phase-0-Befund), bevor neuer Code
   verteilt wird; dreistufiger Vorschlag in `open_point_proposals.md`.

### 12.3 Vorgeschlagene Arbeitspakete

| Paket | Inhalt | Abhängigkeit |
| --- | --- | --- |
| AP-1 Formatkern | Header/Directory/Feature-Chunk-Typen, LE-Primitive, LZ4-Block-Adapter, Validator, Negativtests | Name/Header/LZ4-Entscheidung |
| AP-2 Datenmodell | `world_model_t`, Material/Entity/Cell-Strukturen, Adapter zum Engine-Modell | AP-1 |
| AP-3 Compiler-Backend | `pxcsg/pxbsp/pxvis/pxrad` mit `-format=pxwm`, Zellpartitionierung, Mesh/Kollision/Tessellierung | AP-1/2 |
| AP-4 Runtime | PXWM-Detektion/Loader, PrimeXT-Render-/Server-Adapter, Kollision ohne PhysX-Abhängigkeit | AP-2 |
| AP-5 Licht/Vis | einfacher LDR-Lichtbake, optionale HDR-/Zell-Sichtbarkeitsdaten, Fallbacks | AP-3/4 |
| AP-6 Diagnose/Tests | Validator/Dump, Golden-BSP30-Vergleich, PXWM-Golden/Negativ-/Stress-Tests, Windows-/Linux-x64-CI | AP-1..5 |
| AP-7 Editor | HammerTime-Provider/Editorintegration | **zurückgestellt** (Linux-Portierung) |

## 13. Quellen und Belege

- Phase-0-Audit: `docs/new-map-format/audit.md`,
  `docs/editor-integration/hammertime-audit.md`.
- Anforderungen: `docs/new-map-format/requirements.md`.
- ADR Zellen/Container: `docs/new-map-format/adr_001_cells_and_container.md`.
- Bestehende Engine-/Formatbelege siehe Audit, insbesondere
  `xash3d/common/bspfile.h`, `xash3d/engine/common/mod_bmodel.c`,
  `xash3d/engine/common/model.c`, `xash3d/engine/server/sv_world.c`,
  `xash3d/engine/server/sv_game.c`, `client/render/gl_world_new.cpp`,
  `server/physic.cpp`, `server/physx/physx_impl.cpp`,
  `utils/common/bspfile.*`, `utils/px*/`.
- Namens-/Kollisionsprüfung extern:
  `http://svn.code.sf.net/p/fteqw/code/trunk/specs/bspx.txt` (BSPX),
  `https://quakewiki.org/wiki/BSP2` (BSP2),
  `https://filext.com/file-extension/PXW` und
  `https://extensionfile.net/open/pxw/` (existierende `.pxw`-Belegung).
- LZ4-Blockformat: `https://github.com/lz4/lz4/blob/dev/doc/lz4_Block_format.md`
  (Blockgrenzen, Kompressionssequenzen; kein Frame-Header).

## 13. Implementierungsstand des Prototyps (Phase 2, 22. Dezember 2026)

### 13.1 Vorhandene Artefakte

| Artefakt | Inhalt |
| --- | --- |
| `common/worldformat/pxwm.h`, `pxwm.cpp` | Formatkern (Header/Directory/Chunks), `ParseBytes`/`ParseFile`, `WriteBytes`/`WriteFile`, `ValidateWorld`, `DetectFormat`, `DumpWorld`, Zell-Clipping, Bézier-Tessellierung, einfacher Triangle-Trace, Netzwerk-Origin-Quantisierung |
| `utils/pxwmdump/pxwm_dump.cpp` | CLI-Validator/Dump (`pxwmdump <map.pxwm>`; Exit 0 gültig, 1 ungültig) |
| `tests/pxwm_format_test.cpp` | Roundtrip (LZ4/unkomprimiert), Zell-Clipping, gekrümmte Wand/PATC, Kollision/Trace (inkl. Zellgrenze), unbekannter optionaler Chunk, Netzwerkkoordinate, Format-Probe (BSP29/BSP30/BSP2), Negativtests (CRC/Magic/Header/Truncation/ungültige Referenzen/unbekanntes Pflichtfeature) |
| `common/worldformat/pxwm_runtime.h`, `pxwm_runtime.cpp` | Headless-Runtime-Slice: geladenen `World` indexieren, Welt-/Zellkoordinaten umrechnen, Kollisions-Trace über Zellen, `PATC`-Tessellierung in zell-lokale Render-Meshes, Referenz-Renderer (kamerazell-relativ, Z-Buffer, Material-/Licht-Shading, PPM-Ausgabe) |
| `common/worldformat/pxwm_c_api.h`, `pxwm_c_api.cpp` | C-kompatible Runtime-Brücke für Engine-/Game-Module: opakes Handle, Datei-/Byte-Laden, Weltinfo, Kollisions-Trace, Kollisions-Shape-Export (Kind/Flags/Material/Owner/Cell/Vertex-/Index-/Plane-Pointer), Entity-Abfragen (Classname/Origin/Angles/Cell-ID/KeyValues), Punkt-zu-Zelle und `VISI`-Zellsichtbarkeit; in `pxwm_runtime` eingebunden |
| `utils/pxwmrun/pxwm_run.cpp` | CLI `pxwmrun <map.pxwm> [--render out.ppm --camera x,y,z --look x,y,z --trace ...]`; lädt/validiert, rendert Referenzbild, führt Trace aus |
| `tests/pxwm_runtime_test.cpp`, `tests/pxwm_fixture.h` | Gemeinsame Fixture (zwei Zellen, Boden über Zellgrenze, Bézier-Wand inkl. Kollision, Licht, Entity); Runtime-Test prüft Laden, Transforms, Boden-/Wand-Trace über Zellgrenze, Renderstatistik, Bildpixel und einen PATC-only-World ohne GEOM/Collision |
| `utils/common/pxwm_export.cpp` | Gemeinsamer PXWM-Backend-Kern für `pxcsg -format pxwm` und `pxbsp -format pxwm`: Faces/Vertices/Texinfo/Entities zu Zellen clippen, Materialien/Patches/Lichter/Assets/`COLL` schreiben |
| `pxbsp -format pxwm` | Compiler-Backend-Prototyp: `pxbsp -format pxwm` konvertiert die fertige BSP30-Zwischengeometrie (Faces/Vertices/Texinfo/Entities) in ein PXWM v1 mit 4096er-Zellen, engen zell-lokalen Bounds, symmetrischen Nachbar-IDs, geclippten Render-Dreiecken und separaten `COLL`-Chunks; `patchDef2`-Quellen aus der `.map` werden als `PATC` erhalten, `light`-Entities werden zusätzlich als `WLGT`-Chunks exportiert, Material-Texturnamen landen im `ASET`-Manifest; Standard bleibt `bsp30` |
| `tests/pxwm_compile_test.py` | Python-Integrationstest mit Devkit-Tools (`pxcsg -nowadtextures` -> `pxbsp -format pxwm` -> `pxvis` -> `pxwmdump`; prüft unverändertes `.bsp`, BSP30-Defaultpfad, `PATC`/`WLGT` und `VISI`) |
| `utils/pxvis/pxwm_vis.cpp` | PXWM-Modus von `pxvis`: schreibt optionale globale `VISI`-Liste derzeit als konservativen All-visible-Fallback (alle Zellen je Zelle); portalbasierte PVS/Fein-Sampling offen |
| `utils/pxrad/pxwm_rad.cpp` | PXWM-Metadatenpass von `pxrad`: leitet `WLGT`, je Zelle eine SH9-`LPRB`-Probe und `LMAP`-Seiten (LDR RGB8; mit `-hdr` RGB16F) aus Light-Entities ab, validiert/schreibt PXWM unter Erhalt der übrigen Chunks (einschließlich `CUBE`) |
| `client/render/gl_pxwm.cpp`, `game_dir/glsl/forward/pxwm_{vp,fp}.glsl` | PrimeXT-Client-Renderer für PXWM: GEOM-Batches (Welt `owner_id=0` statisch, Brush-Entity-Batches `owner_id!=0` mit `u_ModelMatrix` aus aktueller Entity-Origin/Angles über `*N`-Submodellname), WAD-Texturen (inkl. maskierter `{`-Texturen mit Alpha-Discard; transparente WAD-Texel werden beim Laden gegen Paletten-Blau via Flood-Fill auf Nachbarfarben erweitert), LDR-LMaps und HDR-LMaps (RGBA16F), `VISI`-Zellfilter (mit All-visible-Fallback; Owner-Batches immer sichtbar), Backface-Culling (`GL_Cull(GL_FRONT)`), Wasser-Alpha, Cubemap-Reflexionen (Standard-Oberflächen mit Reflexionsfaktor 0, nur Wasser/entsprechende Materialien reflektieren), dynamisches Licht (`u_LightOrigin`/`u_LightDiffuse`) |
| `client/render/gl_cubemap.cpp` | `Mod_SetupPxwmCubemaps`: registriert `CUBE`-Probes und Skybox-Default-Cubemap ohne BSP-Lump |
| `xash3d/engine/server/sv_game.c`, `xash3d/engine/server/sv_world.c`, `xash3d/engine/common/pm_trace.c`, `server/physx/physx_impl.cpp` | PXWM-Engineadapter: PXWM-Erkennung/Entities, Vollsichtbarkeits-Fallback (`pfnSetFatPVS`/`PAS`), Wasser-Contents/PMove, PhysX-Weltkollision aus `COLL`; `SV_ClipMoveToEntity` routet `mod_pxwm`-Hüllen (Welt und Brush-Submodelle) über den PhysX-Sweep statt über BSP-Clipnodes (sonst schlagen Monster-Spawns/TestPosition mit der riesigen Bounding-Box fehl); `BuildPxwmCollisionTree` baut zusätzlich lokale Triangle-Meshes je `owner_id` für Brush-Entity-Physik, und `TriangleMeshFromEntity` nutzt sie für `mod_pxwm`-Submodelle (`*N`→Owner-ID aus `ENTS`); `Mod_BoxVisible` umgeht die leere BSP-PVS für PXWM (sonst werden Studio-Modelle wie Monster trotz geladener Entities weggcullt) |
| `CMakeLists.txt`, `utils/CMakeLists.txt`, `utils/pxwmdump/CMakeLists.txt`, `utils/pxwmrun/CMakeLists.txt` | Bibliotheken `pxwm_format`/`pxwm_runtime` (STATIC, `lz4::lz4`) und Tools `pxwmdump`/`pxwmrun` in `devkit/` |
| `vcpkg.json` | LZ4 1.10.0 als Basisdependency |
| `LICENSE`, `NOTICE`, `THIRD_PARTY_NOTICES.md`, `LICENSES/` | Lizenzstufe 1 (Root-Scope, Notices, maschinenlesbare Inventur, GPL/LZ4/Tracy/HammerTime-Texte) |
| `scripts/stage_mod.sh` | Staging der Lizenzdateien nach `mod/primext/` sowie HLAM-`LICENSE.md`/`README.md` |

### 13.2 Exakte Serialisierung (V1-Prototyp)

- Header: 64 Byte; `header_crc32` ist CRC32 über die ersten 56 Byte
  (Bytes 0..55, `header_crc32` dabei als 0 gedacht). Directory-Einträge:
  48 Byte, explizit little-endian; `reserved`-Felder müssen 0 sein.
- Chunk-Nutzlasten sind **unkomprimiert** versioniert; `payload_crc32` gilt
  über die unkomprimierte Nutzlast. LZ4 ist ausschließlich Blockformat
  (`LZ4_compress_default`/`LZ4_decompress_safe`), nur wenn `stored < raw`.
- `INFO`: `u32 flags`, `u32 cell_size`, `i64 grid_origin[3]`,
  `f64 world_min[3]`, `f64 world_max[3]` (80 Byte).
- `STRS`: `u32 count`; je Eintrag `u32 len` + UTF-8-Bytes (kein NUL).
- `MATL`: `u32 count`; je Eintrag 7×`u32`: `id`, `name_ref`, `base_texture_ref`,
  `shader`, `flags`, `surface_flags`, `reserved=0`.
- `ENTS`: `u32 count`; je Entity `u64 id`, `u32 classname_ref`,
  `f64 origin[3]`, `f32 angles[3]`, `u64 cell_id`, `u32 flags`, `u32 kv_count`,
  danach `kv_count` Paare aus `u32 key_ref`, `u32 value_ref`.
- `CELL`: `u32 count`; je Zelle `u64 id`, `i64 origin[3]`,
  `f32 local_min[3]`, `f32 local_max[3]`, `u32 flags`, `u32 neighbor_count`,
  danach `neighbor_count`×`u64 neighbor_id`.
- `GEOM`: ein Chunk pro `cell_id`; `u32 mesh_count`; je Mesh `u64 owner_id`,
  `u32 vertex_count`, Vertex=`f32 position[3]`, `f32 normal[3]`, `f32 uv[2]`,
  `u32 index_count`, `u32 indices[]`, `u32 submesh_count`; je Submesh
  `u32 material_id`, `u32 first_index`, `u32 index_count`,
  `f32 bounds_min[3]`, `f32 bounds_max[3]`.
- `COLL`: ein Chunk pro `cell_id`; `u32 shape_count`; je Shape `u32 kind`,
  `u32 content_flags`, `u32 material_id`, `u64 owner_id`, `u32 vertex_count`,
  `u32 index_count`, `u32 plane_count`, danach `f32 vertices[vertex_count*3]`,
  `u32 indices[index_count]`, `f32 planes[plane_count*4]`.
- `PATC` (optional, ein Chunk pro Patch): `u64 owner_id`, `u32 kind (=1)`,
  `u32 u_count`, `u32 v_count`, `u32 material_id`, `f32 tolerance`,
  `u32 has_uv`, `f64 control_points[u*v*3]`, optional
  `f32 control_uvs[u*v*2]`; `cell_id` ist die Ankerzelle.
- `WLGT` (optional, ein Chunk pro `cell_id`): `u32 light_count`; je Licht
  `u64 id`, `u32 type`, `u32 flags`, `f64 origin[3]`, `f32 color[3]`,
  `f32 intensity`, `f32 radius`.
- `VISI` (optional, global): `u32 cell_count`; je Zelle `u64 cell_id`,
  `u32 visible_count`, `u64 visible_ids[visible_count]`; Einträge müssen auf
  existierende Zellen verweisen, doppelte Zell-IDs/Listenwerte sind ungültig.
  Fehlt `VISI` oder fehlt der Kamerazell-Eintrag, bleiben alle Zellen sichtbar.
- `CUBE` (optional, global): `u32 count` (max. 4096); je Probe `i32 origin[3]`,
  `u32 size` (max. 2048, 0 wird als 256 behandelt). Der Exporter übernimmt
  `env_cubemap`-Positionen aus dem BSP-Cubemap-Lump (`g_dcubemaps`); der
  Client erzeugt daraus `world->cubemaps` inkl. Skybox-Default-Cubemap und
  baut sie mit der bestehenden Cubemap-Pipeline. Fehlt `CUBE`, bleibt der
  bisherige Fallback auf die Default-/Stub-Cubemap aktiv.
- `ASET` (optional, global): `u32 asset_count`; je Asset `u32 path_ref`,
  `u32 flags`, `u32 crc32`, `u64 expected_size`; Pfade kommen aus `STRS`,
  müssen nichtleer und eindeutig sein. Der Compiler-Prototyp füllt bisher
  Material-Texturnamen mit `expected_size=0`, `crc32=0`, `flags=0`; Auflösung
  gegen WAD-/Asset-Dateien und Hashprüfung folgen.
- `LPRB` (optional, ein Chunk pro `cell_id`): `u32 probe_count`; je Probe
  `f32 position[3]` (zell-lokal, bei globaler Zelle Weltkoordinaten),
  `f32 sh[9][3]` (reale orthonormale SH9-Radiance-Basis, RGB). Proben müssen
  auf existierende Zellen/Positionen innerhalb der Zell-Bounds verweisen.
- `LMAP` (optional, ein Chunk pro `cell_id`): `u32 page_count`; je Seite
  `u32 width`, `u32 height`, `u32 format` (`0` = LDR RGB8, `1` = HDR RGB16F),
  `u32 data_size`, `u8 data[data_size]` (`width*height*3` Byte bei RGB8,
  `width*height*6` Byte mit je drei little-endian binary16-Werten bei RGB16F;
  HDR-Werte müssen nichtnegative endliche Halbfloats sein); danach
  `u32 binding_count`; je Bindung `u32 material_id`, `u64 owner_id`,
  `u32 page_index` (lokal zur Zelle), `f32 uv_min[2]`, `f32 uv_max[2]`.
  Seiten sind zell-lokal adressiert; Bindings müssen auf existierende
  Zelle/Material/Owner und eine Seite derselben Zelle verweisen,
  `uv_max >= uv_min`, endliche Werte.

### 13.3 Bewusste Prototyp-Grenzen

- Entity-IDs sind im Prototyp ≥ 1; `owner_id = 0` steht für die statische Welt und implizierten Weltspawn (kein eigenes Weltspawn-Entity im `ENTS`-Chunk).
- `VISI`, `ASET`, `LPRB` und `LMAP` sind als optionale Chunks implementiert
  (Roundtrip, Validierung, Dump; `ASET` zusätzlich Compiler-Ausgabe der
  Material-Texturnamen, `LPRB`/`WLGT` und `LMAP`-Seiten im
  `pxrad`-Metadatenpass). `LMAP` nutzt im Prototyp 32×32-Seiten pro
  Zelle/Material und UV-Bindings in LDR RGB8 (`format=0`) oder mit
  `pxrad -hdr` in HDR RGB16F (`format=1`, nichtnegative endliche
  binary16-Werte, `FEATURE_LIGHTMAP_HDR`); fehlende optionale Vorkommen werden
  übersprungen, unbekannte optionale Chunks beim Schreiben erhalten
  (`World::unknown_chunks`).
- Zell-Clipping ist für Dreiecke implementiert (`ClipTriangleToCell`,
  Sutherland-Hodgman, `double`, `epsilon=1e-4`, Flächenfilter `1e-6`);
  Vertex-Weld (exakte Dedup für Render- und Kollisionsvertices) und
  Duplikat-/Degenerat-Entfernung für Kollisionstriangles sind im
  Compiler-Backend umgesetzt; Konvex-Hull-Splitting und Stitching folgen (AP-3).
- Bézier-Tessellierung ist eine deterministische uniform-adaptive
  Bernstein-Auswertung (max. 64 Segmente/Kante, Prototyp getestet mit 24 Segmenten);
  `PATC` bleibt optional und quellsynchron. NURBS/Trim folgen nicht in V1.
- Der Netzwerk-Helfer (`EncodeNetworkOrigin`/`DecodeNetworkOrigin`) bildet
  `3×int16 grid + 3×int16 local` (1/8-Einheit relativ Zellmitte) ab und ist
  getestet; die Engine-Protokollerweiterung/Capability und die
  V1-Übergangsvalidierung sind Teil von AP-4 (Runtime), nicht des
  Formatkerns. BSP30 bleibt unverändert.
- Der Runtime-Slice ist **headless**: `pxwm_runtime` und `pxwmrun` beweisen
  Laden, Zelltransforms, Kollision über Zellgrenzen und Referenz-Rendering mit
  der Fixture (inkl. Kamerazell-relativer Projektion); `pxwm_c_api.h` stellt
  dieselbe Welt als C-ABI-Handle für Engine-/PrimeXT-Adapter bereit und
  exportiert neben Info/Trace/Entities nun auch Kollisions-Shapes mit
  Vertex-/Index-/Plane-Pointern (gültig bis `pxwm_world_free`) für den
  Server/PhysX-Adapter.
  Der erste Engine-Slice
  (`common/pxwm_probe.h`, `engine/common/model.c`) erkennt PXWM-Dateien
  deterministisch, prüft Header-/Directory-Bounds und lehnt ungültige oder
  noch nicht unterstützte PXWM-Karten mit klarer Meldung ab, statt sie als
  BSP30 zu parsen. Als Adapter-Grundlage parst der dependency-freie
  C-Reader `common/worldformat/pxwm_meta.h/.c` Header, `INFO`, `STRS`, `ENTS`
  (als Valve-Entity-Text inkl. `pxwm_id`/`pxwm_cell`), `MATL` und `CELL` mit
  eingebettetem LZ4-Blockdecoder (Standalone-Test `tests/pxwm_meta_test.c`).
  Der erste dedizierte Server-Slice ist verdrahtet: `Mod_LoadModel` akzeptiert
  PXWM nur bei `Host_IsDedicated()`, legt ein `mod_pxwm`-Modell mit Bounds,
  Entities und einzelnem Empty-Leaf an; der PrimeXT-Server ueberspringt den
  BSP-Parser und baut in `CPhysicPhysX::BuildPxwmCollisionTree` ein
  PhysX-Triangle-Mesh aus den C-API-Kollisionsshapes (Zellursprung inklusive).
  Der PrimeXT-OpenGL-Client-Renderer und der lokale Listen-Server sind
  inzwischen verdrahtet: `client/render/gl_pxwm.cpp` lädt `GEOM`/`MATL`/`LMAP`/
  `CUBE`/`ENTS` aus dem PXWM-Modell, rendert Zellen mit optionaler `VISI`-
  Filterung, WAD-Materialtexturen, LDR-Lightmaps (32×32-Seiten) und
  HDR-Lightmaps (RGB16F als RGBA16F-Textur über den Engine-Uploader),
  translucentes Wasser und Cubemap-Reflexionen (`u_EnvMap`), und der Server
  baut die
  PhysX-Kollision aus `COLL` (inkl. Wasser-Contents über `SV_WaterLinks`/
  `PM_PointContents`). Seit AP-4 werden im PXWM-Fall alle Entities
  vollsichtbar an den Client gesendet (`pfnSetFatPVS`/`pfnSetFatPAS` liefern
  `NULL`), weil die BSP-Leaf-/Cluster-PVS für PXWM noch nicht existiert;
  `env_static`-Modelle, `env_dynlight` und andere dynamische Entities werden
  dadurch korrekt übertragen. Zusätzlich lädt der Server die PXWM-Zell-/VISI-
  Metadaten einmal pro Map über den dependency-freien C-Reader
  (`PXWM_MetaLoadCells`, `common/worldformat/pxwm_meta.h`) und filtert Entities
  in `AddToFullPack` über `PXWM_MetaPointCell`/`PXWM_MetaCellVisible` anhand der
  optionalen `VISI`-Zellliste (inkl. vertikaler Zellspalten); `GEOM`/`COLL`/
  `ENTS`/`STRS` werden für diesen Visibility-Pfad nicht dekodiert. Fehlt `VISI`
  oder liegt eine Entity außerhalb der Zellen, bleibt der konservative
  Alles-sichtbar-Fallback aktiv.
  Dynamische Lichter werden im PXWM-Shader über
  `u_LightOrigin`/`u_LightDiffuse` (nächstes aktives Punkt-/Spot-DLight)
  addiert. Die V1-Übergangsbrücke für das Netzwerkprotokoll ist umgesetzt:
  `ValidateWorld`/`PXWM_MetaLoad` lehnen initiale Entities außerhalb von
  ±32767 (16-Bit-`MSG_WriteCoord` bei `ENGINE_WRITE_LARGE_COORD`) mit
  Diagnose ab. Zur Laufzeit prüft der Server auf PXWM-Karten jede Entity
  über `PXWM_ValidateNetworkOrigin`/`pxwm::IsWithinNetworkRangeV1` und
  verweigert Spawn (`DispatchSpawn`) bzw. Netzwerk-Transfer (`AddToFullPack`)
  mit Diagnose statt still zu clampen; BSP30 bleibt unberührt. Die
  vollständige zell-lokale Protokoll-Capability und Portal-/Fein-PVS bleiben
  offene AP-4-Punkte. Für Streaming stellt
  `PXWM_MetaLoadStream` (`pxwm_meta.h/.c`) einen Random-Access-Reader bereit,
  der Header, Directory und nur die benötigten Metadaten-Chunks liest;
  `SV_ReadEntityScript` nutzt ihn für die PXWM-Map-Validierung,
  `Mod_LoadPxwmModelStream` in `engine/common/model.c` für den Model/Loader-
  Pfad und `PXWM_MetaLoadCells`/`PXWM_MetaLoadCellsStream` für reine Zell-/
  VISI-Metadaten (Server-Entity-Culling), sodass diese Pfade keine vollständige
  RuntimeWorld aufbauen. `tests/pxwm_meta_test.c` prüft den Streaming- und
  Zellmetadaten-Pfad; ein Smoke-Test mit der PXWM-Fixture lud Modell und
  Client-Renderer erfolgreich. Die Adapter (Renderer/PhysX) laden die Datei
  weiterhin vollständig über ihre Datei-Callbacks; selektives asynchrones
  Zell-Streaming von `GEOM`/`COLL` bleibt offen.
  Der Engine-Loader versucht bei fehlender `maps/<name>.bsp` automatisch
  `maps/<name>.pxwm`; der Server-PhysX-Adapter nutzt denselben Fallback beim
  Nachladen der Kollisionsdatei. BSP30 bleibt unveraendert.
- Der Referenz-Renderer nutzt flache Materialfarben, Punktlichter aus
  `WLGT`/`light`-Entities, SH9-Proben und `LMAP`-Lightmaps (LDR RGB8 oder HDR
  RGB16F) mit perspektivkorrektem Per-Pixel-UV-Sampling (keine Textur-
  Sampling-Schattierung, keine Schatten); Kollisions-Trace deckt
  Triangle-Meshes ab, Konvex-Hull-Planes noch nicht.
- Der Runtime-Layer tesselliert `PATC`-Quell-Patches beim Indexaufbau
  deterministisch in zell-lokale Render-Meshes. `GEOM` bleibt die kanonische
  V1-Renderdarstellung; die `PATC`-Tessellierung wird nur für Welten ohne
  `GEOM`-Meshes gerendert, damit Compiler mit Quell- und Mesh-Ausgabe keine
  Fläche doppelt rasterisieren. Ein PATC-only-World ohne `GEOM`/`COLL` wird
  korrekt dargestellt.
- `LPRB`-SH9-Proben addieren eine zell-lokale Ambient-/Direktlichtnäherung im
  Referenz-Shading (Skalierung 0.35); `LMAP`-Seiten (LDR RGB8 oder HDR RGB16F)
  werden im Rasterizer
  perspektivkorrekt pro Pixel über die interpolierte Material-UV gesampelt und
  mit 35% dynamischem Shading / 65% Lightmap × Materialfarbe gemischt; ohne
  Probeneintrag bleibt das bisherige Fill-/Punktlicht-Shading aktiv.
  `VISI`-Einträge begrenzen die Referenzdarstellung auf die für die
  Kamerazelle gelisteten Zellen; fehlt der Eintrag, bleibt der konservative
  Alle-sichtbar-Fallback aktiv. `pxvis map.pxwm` schreibt `VISI` derzeit als
  konservativen All-visible-Fallback (alle Zellen je Zelle), weil die frühere
  27-Stichproben-Line-of-Sight-Probe in großen Zellen besonders an Türen und
  dünnen Wänden Zellen fälschlich ausblendete (sichtbares „Void“-Problem);
  Welten ohne Kollisionsgeometrie bleiben ohnehin vollständig sichtbar.
  Feinere Portal-/PVS-Optimierung und Streaming-Culling folgen.
- Der Prototyp lädt die vollständige Datei in den Speicher; selektives
  Zell-Streaming und Chunk-Größen über 256 MiB sind nicht Teil von V1.
- Compiler-Backend-Stand: `pxbsp -format pxwm` ist der erste konvertierende
  Backend-Slice. Er berechnet enge lokale Zell-Bounds aus der geclippten
  Geometrie und schreibt symmetrische Nachbar-IDs für direkt benachbarte
  geladene Zellen (sechs Gitterrichtungen). `patchDef2`-Blöcke werden aus der
  nebenliegenden `.map` gelesen und als `PATC`-Quellen (4x4-Kontrollpunkte
  inkl. UVs, Ankerzelle über den Schwerpunkt, Material aus der Patch-Textur)
  serialisiert; das CSG-tessellierte `GEOM` bleibt kanonische Rendergeometrie.
  `light`-Entities werden mit Farbe, Intensität/Radius-Keys in `WLGT`-Chunks
  gespiegelt; der Runtime-Layer führt WLGT und Entity-Lichter über die
  Quellposition zusammen, damit eine Lichtquelle nicht doppelt beleuchtet.
  `pxcsg -format pxwm` schreibt direkt ein PXWM aus allen CSG-Faces,
  gruppiert nach Modell: Weltspawn (`owner_id=0`) plus Brush-Entity-Faces
  (Submodelle `*N`, `owner_id = N`) inklusive `model=*N` und
  `pxwm_mins/maxs`-Keys in `ENTS` (auch für unsichtbare Nodraw-Trigger, deren
  Bounds aus den Map-Entity-Bounds initialisiert werden), 4096er-Clipping,
  `COLL`, Entities, `PATC` aus der `.map`, `WLGT`, `ASET`, und überschreibt
  keine `.bsp`. Zuvor enthielt der direkte Pfad nur Weltspawn-Faces und keine
  Entity-Submodelle; dadurch fehlten im Spiel alle Brush-Entities (Türen,
  Wände, Trigger). `pxbsp -format pxwm` bleibt der BSP-basierte Pfad für
  partitionierte Faces. `pxvis` unterstützt `.pxwm` als Prototyp (siehe oben,
  aktuell All-visible), `pxrad` führt für `.pxwm` einen WLGT/SH9-`LPRB`-
  Metadatenpass inklusive `LMAP`-Seiten aus (LDR RGB8 oder mit `-hdr` HDR
  RGB16F); Radiosity, Per-Pixel-Atlas-Packing und getrennte
  Kollisionsoptimierung fehlen noch (Collision wird aus denselben Faces
  abgeleitet). Fehlende WAD-Texturen fallen auf Material `default` zurück; der
  BSP30-Pfad bleibt Default und unverändert. Brush-Entity-Physik nutzt
  inzwischen lokale `owner_id`-Triangle-Meshes aus `COLL`; `func_door`/
  `func_wall` erhalten kinematische/statische Actor-Shapes, Trigger mit
  gültigen `pxwm_mins/maxs` ihre Trigger-Boxen. Entities mit Nullgröße (z. B.
  `monster_furniture` mit leeren Model-Bounds) überspringen ihre Box-Physik mit
  Warnung statt eine ungültige PxGeometry zu erzeugen; Monster-Studio-Modelle
  werden über den `Mod_BoxVisible`-PXWM-Fallback sichtbar. Brush-Entity-Meshes
  werden im Client nicht mehr statisch in den Welt-Batch geschrieben: der
  Renderer trennt `owner_id=0` (Welt) von `owner_id!=0` (Entities), ermittelt
  die Entity über den `*N`-Submodellnamen und zeichnet mit deren aktueller
  Origin/Angles (`u_ModelMatrix` im PXWM-Vertexshader), sodass bewegliche Türen
  und Plattformen ohne Neubacken folgen.
- Lizenzstufe 1 ist umgesetzt; die rechtliche Freigabe der Legacy-Dateien
  (Stufe 2, Entscheidung A/B/C) bleibt offen und wird nicht durch die neuen
  Dateien ersetzt.

