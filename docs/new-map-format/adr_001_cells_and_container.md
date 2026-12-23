# ADR-001: Zellstruktur, Container und Koordinaten für PXWM

- Status: **Angenommen** (Name/Magic/Endung, Renderer, Kompression, Raster
  4096, Clipping, V1-Bézier, zell-lokale Netzwerkkoordinate und Lizenzstufe 1
  bestätigt); Formatkern als Phase-2-Prototyp umgesetzt, Details in
  `format-proposal.md`, Abschnitt 13
- Datum: 22. Dezember 2026
- Bezug: `plans/bsp-next.md`, `docs/new-map-format/audit.md`,
  `docs/new-map-format/requirements.md`,
  `docs/new-map-format/format-proposal.md`

## Kontext

Das bestehende BSP30-Format ist ein einzelner BSP-Baum mit globalen
Lump-Arrays, 16-Bit-Indizes in zentralen Strukturen und weltweiten Grenzen
(±32768 in den Compilern). PrimeXT-Renderer und -Server parsen die Rohdaten
zusätzlich zum Engine-Loader; der Server leitet PhysX-Kollision heute aus den
Renderflächen ab. Die globale PVS-/Leaf-Struktur und die PhysX-Sanity-Grenze
(±32768) sind nicht ohne Weiteres auf sehr große Welten übertragbar.

Das neue Format muss daher:

- Zellen mit stabilen IDs und Bounds bereits in V1 strukturell enthalten,
- 64-Bit-Datei-Offsets und unabhängige Zellpayloads ermöglichen,
- globale und zell-lokale Daten unterscheiden,
- V1 vollständig laden können, ohne späteres selektives Laden/Entladen zu
  blockieren,
- große Weltkoordinaten ohne Float32-Verlust in Zellnähe speichern und
- BSP30 als separaten Legacy-Pfad unverändert lassen.

## Entscheidung

### 1. Container: eine Datei mit Zell-Directory

PXWM V1 verwendet **eine Datei** (`.pxwm`) mit:

- 64-Byte-Header (Magic `PXWM`, Major/Minor-Version, 64-Bit-Größen/Offsets,
  Feature-Masken, CRC),
- einer zentralen Chunk-Directory mit 48-Byte-Einträgen (Typ, Flags, eigene
  Version, `cell_id`, Offset, gespeicherte/entspannte Größe, CRC),
- globalen Chunks (`cell_id = UINT64_MAX`) und zell-lokalen Chunks
  (`cell_id` ≥ 1),
- 16-Byte-Ausrichtung und explizit little-endian kodierten Payloads,
- optionaler Chunk-Kompression mit **LZ4-Blockformat** (Codec 1, kein
  LZ4-Frame; `FEATURE_COMPRESSION_LZ4`). Die Dekodierung ist auf die exakte
  `uncompressed_size` begrenzt und wird zusätzlich per CRC geprüft.

Ein globaler `CELL`-Chunk beschreibt Zell-ID, ganzzahligen Ursprung
(`int64[3]`), lokale Bounds (`float32[6]`) und optionale Nachbar-/
Übergangsreferenzen. Jede Zelle besitzt eigene `GEOM`-/`COLL`-Chunks; Licht-
und Quellmetadaten sind optional pro Zelle oder global. Die vollständige
Struktur steht in `format-proposal.md`.

**Abgelehnt:** Manifest plus separate Zellpakete als V1-Primärstruktur
(Variante B) – höhere Pfad-/Paketkomplexität und mehr Fehlerfälle bei
Verteilung und atomarer Aktualisierung. Die Zellpayload-Struktur bleibt aber so
unabhängig, dass eine spätere externe Paketierung oder ein Streaming-Manifest
dieselben Zellchunks referenzieren kann, ohne die Chunksemantik zu ändern.

**Abgelehnt:** PXED-/BSP30-Erweiterung (Variante C) – BSP30-Layouts und
Laufzeitgrenzen würden die neuen Anforderungen (Zellen, getrennte Kollision,
große Offsets, Meshes) weiter einschränken und den Legacy-Pfad gefährden.

### 2. Streaming-Verhalten

- **V1-Lader:** liest Header und Directory, validiert die gesamte Datei bzw.
  alle angeforderten Chunks und lädt **alle Zellen vollständig** in das
  gemeinsame Weltmodell. Fehler in erforderlichen Daten verhindern ein
  inkrementelles Teil-Laden.
- **Spätere Stufe:** kann die Directory nach `cell_id` filtern, globale Chunks
  einmal laden und Zellchunks gezielt lesen/freigeben. Die dafür nötigen
  Identitäten, Offsets, Bounds und Referenzen sind in V1 enthalten.
- **Nicht im Format:** Streaming-Budget, Vorladeabstand, Eviction-Policy,
  Threadingmodell, Dateisystem-/Netzwerkprotokoll. Diese bleiben
  Laufzeitpolitik.
- **Nachbarschaft:** optionale Nachbar-IDs im `CELL`-Chunk; ein Fehlen ist
  gültig und erlaubt eine spätere Ableitung aus Bounds/Portalen.

### 3. Zellbindung und Aufteilung

- V1-Compiler verwenden ein uniformes Zellraster (bestätigter Default
  `cell_size = 4096` Einheiten, Potenz von zwei 1024..32768, `grid_origin` in
  `INFO`; Begründung in `open_point_proposals.md`), speichern aber explizite
  Zell-Bounds.
- Render-Dreiecke und Kollisionskörper der **statischen Welt** (`owner_id = 0`)
  werden deterministisch an Zellgrenzen geteilt; die geteilten Teile behalten
  eine Quell-/Owner-ID. Kurven/Patches werden vorher tesselliert; optionale
  Kontrollstrukturen werden nicht zerschnitten.
- Entities werden nicht zerschnitten. Sie bleiben in der globalen
  Entity-Tabelle mit explizitem `scope` (`GLOBAL`/`CELL`) und optionaler
  `cell_id`. Geometrie/Kollision von Brush-Entities (`owner_id != 0`) wird als
  intaktes Objekt (global/ankerzellbezogen) gespeichert und nicht statisch
  zerschnitten, damit bewegte Brush-Entities gültig bleiben (siehe
  `open_point_proposals.md`, Abschnitt 1.4).
- Zell-IDs sind `uint64` ≥ 1, innerhalb der Datei eindeutig und deterministisch
  vom Compiler vergeben. Vorschlag: gepackte Rasterindex-ID mit 21 Bit je Achse
  (Bias/Details in `open_point_proposals.md`, Abschnitt 1.2); die
  Directory-Reihenfolge ist keine Semantik.

### 4. Koordinaten- und Präzisionsmodell

- **Lokale Render-/Kollisionsdaten:** `float32` relativ zum Zellursprung.
- **Zellursprung:** `int64` in Karten-Einheiten; kein Float-Ursprung in der
  Datei.
- **Globale Entities:** `double` (IEEE-754 little-endian); zellbezogene
  Entities müssen auf dieselbe Weltposition abbildbar sein.
- **V1-Grenze:** `|Weltkoordinate| <= 1.048.576` Einheiten (±2^20) je Achse,
  endlich und validiert. Das ist 32× die BSP30-Compiler-Weltgrenze ±32768;
  die On-Disk-Felder sind 64-Bit/`double` und nicht auf diese Laufzeitgrenze
  beschränkt. Eine spätere Erhöhung ist ein bewusster Versions-/Runtime-Schritt.
- **Renderer:** Zell-/kamerarelative Float32-Koordinaten; keine vorherige
  Rundung globaler Koordinaten auf Float32.
- **Kollision/PhysX:** statische Kollision wird zell-lokal gespeichert und
  abgefragt; PhysX nutzt zell-lokale Meshes/Shapes bzw. eine explizite
  Verschiebung. Der aktuelle PhysX-Sanity-Bereich (±32768) wird nicht
  stillschweigend überschritten; zellübergreifende Traces führt der
  Engine-Adapter zusammen.
- **Netzwerk:** Bestehende Protokollgrenzen werden nicht als gelöst
  behauptet. V1 speichert präzise Weltkoordinaten und dokumentiert/validiert
  den unterstützten Entity-Bereich; eine spätere Protokoll- oder
  synchronisierte Origin-Rebasing-Erweiterung bleibt Folgearbeit. Kein stilles
  Clamping.

### 5. Auswirkungen auf die Laufzeit

- **Engine:** gemeinsames `world_model_t` (Zellen, Meshes, Collider,
  Materialien, Entities, optionale Lichter); PXWM-Loader liefert dorthin.
  BSP30 bleibt zunächst im bestehenden `model_t`/Lump-Pfad; eine Übergangs-
  schicht wird nur für gemeinsame Konsumenten eingeführt.
- **Client-Renderer:** Der finale Renderer für PXWM ist **PrimeXT**; weitere
  Renderer-/Schnittstellen können später additiv ergänzt werden. Der
  PrimeXT-Renderer erhält einen neuen additiven Pfad über die dokumentierte
  `client/render_api`-Grenze; kein Wiederverwenden des BSP-Rohparsers für
  PXWM, keine BSP30-Fallbackdarstellung. Renderer ohne Adapter werden für
  PXWM abgelehnt.
- **Server:** Kollision/Materialien aus `COLL`-/`GEOM`-Chunks; PhysX ist ein
  optionales Backend, kein Ladepfad-Erfordernis. Cache-Schlüssel enthalten
  Format-/Geometrie-Hash.
- **Sichtbarkeit:** V1 kann ohne `VISI` alle geladenen Zellen als potenziell
  sichtbar behandeln (korrekt bei vollständigem Laden); `VISI` ist optional
  und später erweiterbar. BSP30-PVS bleibt sein eigener Pfad.
- **Editor (zurückgestellt):** Zell-IDs/Bounds, Meshes, Kurvenquellen,
  getrennte Collider und globale/lokale Daten sind im Format adressierbar;
  Provider-/UI-Anbindung folgt nach der Linux-Portierung von HammerTime.

## Konsequenzen

Positiv:

- Eine Datei bleibt einfach zu verteilen, zu versionieren und zu prüfen.
- Zellen sind bereits strukturell unabhängig und können später selektiv
  geladen werden.
- Getrennte Collision und 64-Bit-Offsets werden nicht durch BSP30-Layouts
  blockiert.
- Klare Trennung von Legacy-BSP30 und neuem Pfad.

Nachteile / Aufwand:

- Clipping von Render-Dreiecken und konvexen Collidern an Zellgrenzen ist
  Compileraufwand und braucht Sorgfalt bei numerischen Toleranzen/Quell-IDs.
- PhysX und Renderer müssen zell-lokal/relativ arbeiten; die heutige globale
  PhysX-Sanity und der globale BSP-PVS-Pfad können nicht einfach kopiert
  werden.
- Das gemeinsame Weltmodell und die additiven Renderer-/Server-APIs sind
  Architekturarbeit, die schrittweise und ohne BSP30-Regression erfolgen muss.
- Netzwerkkoordinaten für weit entfernte dynamische Entities bleiben ein
  separater offener Arbeitspunkt.

## Bestätigte Entscheidungen

- Name/Magic/Dateiendung: `PXWM` / `.pxwm`.
- Finaler Renderer: PrimeXT; weitere Schnittstellen später additiv.
- Chunk-Kompression: LZ4-Blockformat je Chunk (kein Frame), vcpkg-Port
  `lz4` 1.10.0 (BSD-2-Clause).
- Zellraster: uniform `cell_size = 4096` (Potenz von zwei 1024..32768,
  Default 4096), V1-Weltgrenze ±2^20, gepackte 21-Bit-Zell-IDs; Clipping der
  statischen Welt in `double` per Sutherland-Hodgman, Toleranzen
  `EPS_CLIP=1e-4`/Fläche `<1e-6`, Brush-Entities und `PATC` intakt/global.
- Curve-Typen: V1 nur tensor-product Bézier-Patches (2..32 Kontrollpunkte je
  Achse), `PATC` optional, adaptive Tessellierung; NURBS/Trim später.
- Netzwerk große Entities: Ziel ist die zell-lokale Koordinate
  `3×int16 grid + 3×int16 local` (1/8-Einheit relativ Zellmitte); Codec im
  Formatkern umgesetzt/getestet, Engine-Protokoll-Capability und
  V1-Übergangsvalidierung folgen in AP-4.
- Lizenzstufe 1: Root-`LICENSE` nur für PrimeXT-eigene Beiträge, `NOTICE`,
  `THIRD_PARTY_NOTICES.md`, `LICENSES/` (GPL-3.0-or-later, LZ4, Tracy,
  HammerTime, Inventur) und Staging; Stufe 2 (Rechtsprüfung Legacy) offen.

## Offene Punkte

1. Umfang der optionalen Zell-Sichtbarkeit in V1: `VISI` ist implementiert
   und wird im Client-Renderer sowie serverseitig in `AddToFullPack` über die
   leichten `PXWM_MetaLoadCells`/`PXWM_MetaPointCell`/`PXWM_MetaCellVisible`
   Metadatenabfragen zur Filterung genutzt; ohne `VISI`/Zelltreffer gilt
   weiterhin der konservative Alles-sichtbar-Fallback. `pxvis` schreibt aktuell
   einen all-visible `VISI`-Chunk (der frühere 27-Sample-LOS-Test blendete
   Zellen hinter Türen fälschlich aus); feine Portal-PVS und
   Netzwerk-Capability bleiben offen; Metadaten-Streaming ist über
   `PXWM_MetaLoadStream`/`PXWM_MetaLoadCellsStream` und den Engine-Modellpfad
   begonnen, selektives Zell-Streaming von `GEOM`/`COLL` in Renderer/PhysX ist
   noch offen.
2. Konvex-Hull-Splitting/Stitching im Compiler-Backend (AP-3) sowie
   Engine-Loader/Runtime-Erweiterungen (AP-4); `LMAP`/`LPRB`/`VISI`/`ASET`/
   `CUBE` sind implementiert (`LMAP` LDR RGB8 sowie mit `pxrad -hdr` HDR
   RGB16F), Radiosity und feinere Kollisionsoptimierung bleiben offen.
3. Engine-Netzwerkprotokoll-Capability für PXWM-Entities (AP-4); die
   V1-Übergangsvalidierung für initiale ENTS und dynamische Entity-Positionen
   (Spawn-/Transfer-Verweigerung außerhalb ±32767) ist umgesetzt.
4. Rechtliche Freigabe der Legacy-Dateien (Entscheidung A/B/C) und
   Release-Paketierung.
