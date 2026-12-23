# Offene Punkte – konkrete Vorschläge

Stand: 22. Dezember 2026. Bezug:
`docs/new-map-format/requirements.md`,
`docs/new-map-format/format-proposal.md`,
`docs/new-map-format/adr_001_cells_and_container.md`,
`docs/new-map-format/audit.md`.

Dieses Dokument macht für die vier noch offenen Punkte konkrete
Umsetzungsvorschläge. Die Vorschläge wurden am 22. Dezember 2026 als
Umsetzungsgrundlage bestätigt (Name/Magic/Endung `PXWM`/`.pxwm`, finaler
Renderer PrimeXT, LZ4-Blockkompression; Zellraster 4096, Clipping-Regeln,
zell-lokale Netzwerkkoordinate, V1-Bézier-Patches und Lizenzstufe 1). Der
Stand der Umsetzung steht in `format-proposal.md`, Abschnitt 13.

## 1. Zellraster und Clipping

### 1.1 Vorschlag: 4096-Einheiten-Raster, konfigurierbar

**Empfehlung: `cell_size = 4096` Einheiten als V1-Default**, uniformes,
achsenparalleles Raster mit `grid_origin = (0,0,0)` und Zellgrenzen bei
Vielfachen von 4096. `cell_size` bleibt in `INFO` gespeichert und muss eine
Potenz von zwei im Bereich 1024..32768 sein; der Loader verwendet immer die
expliziten `CELL`-Bounds, nicht eine hartkodierte Rasterformel.

Begründung:

- 8192 ist für kleine/mittlere GoldSrc-Karten zu grob: Eine typische
  8192-breite Karte bestünde aus einer einzigen Zelle; Streaming/Culling
  hätte keine Zellgrenze zur Verfügung. Mit 4096 ergeben sich mindestens
  2×2 Zellen über einer solchen Karte.
- 4096 begrenzt die lokalen Float32-Koordinaten auf 4096 Einheiten
  (Float32-Auflösung dort etwa 0.0005 Einheiten) und hält einzelne
  Zell-Chunks kleiner als 8192-Zellen.
- Die spätere Netzwerkkoordinate (Abschnitt 2) passt mit 1/8-Einheiten-
  Quantisierung genau in ein signed 16-Bit-Feld: lokale Koordinaten relativ
  zur Zellmitte liegen in [-2048, +2048] Einheiten, ×8 ergibt
  [-16384, +16383]. Bei 8192 würde das nicht mehr in 16 Bit passen.
- Die Zahl nichtleerer Zellen wächst gegenüber 8192 um bis zu 8× (3D), aber
  die Directory ist sparse und V1 lädt ohnehin alle Zellen. Die zusätzlichen
  Clipping-Schnitte an Zellgrenzen sind Compilerarbeit; der Nutzen für
  Streaming und Physik-Lokalität überwiegt.

V1-Grenzen bleiben `|Weltkoordinate| <= 1.048.576` Einheiten (±2^20) je
Achse. Bei 4096 sind das ±256 Zellindizes je Achse; bei der kleinsten
erlaubten Zellgröße 1024 sind es ±1024. Das passt in die vorgeschlagene
Zell-ID-Kodierung.

### 1.2 Stabile Zell-IDs aus Rasterindizes

Statt fortlaufender IDs (die beim Einfügen einer Zelle alle späteren IDs
verschieben) wird die Zell-ID deterministisch aus dem Rasterindex gebildet:

```text
BIAS = 1 << 20
gx = floor((world_x - grid_origin.x) / cell_size)
gy = floor((world_y - grid_origin.y) / cell_size)
gz = floor((world_z - grid_origin.z) / cell_size)

cell_id = ((uint64)(gx + BIAS) << 42)
        | ((uint64)(gy + BIAS) << 21)
        |  (uint64)(gz + BIAS)
```

- Jede Achse hat 21 Bits mit Bias; der gültige Indexbereich ist
  `[-2^20, 2^20 - 1]`; die ID belegt 63 Bit.
- `0` und `UINT64_MAX` bleiben reserviert (global = `UINT64_MAX`).
  Innerhalb der V1-Weltgrenze und `cell_size >= 1024` liegt jede ID
  oberhalb von 0.
- Die ID ist unabhängig von der Anzahl/Reihenfolge anderer Zellen und bleibt
  bei einem Neubau mit denselben Rasterparametern stabil. Änderungen an
  `cell_size`/`grid_origin` sind Format-/Neubauänderungen und werden im
  `INFO`-Chunk gespeichert.
- Zellursprung: `origin = grid_origin + (gx, gy, gz) * cell_size` als
  `int64`; lokale Koordinaten liegen in `[0, cell_size]` (bzw. für
  entity-eigene Objekte siehe 1.5).

### 1.3 Clipping der statischen Welt

Grundregel: **Nur statische Weltgeometrie (`owner_id = 0`) wird an
Zellgrenzen zerschnitten.** Alle Clipping-Berechnungen laufen im Compiler in
`double`; in die Datei gehen erst die lokalen `float32`-Koordinaten relativ
zum Zellursprung.

**Render-Dreiecke**

1. Ausgangsdaten sind Dreiecke (aus Brushes, importierten Meshes oder
   tessellierten Patches), jeweils mit Material, UV, Normalen/Tangenten und
   Owner-/Quell-ID.
2. Für jede Zelle werden die sechs AABB-Ebenen angewendet. Ein Dreieck wird
   per Sutherland-Hodgman gegen jede Ebene geclippt; das Ergebnis wird als
   konvexes Polygon deterministisch trianguliert (Fächer ab dem ersten
   erhaltenen Vertex). Dreiecke, die vollständig in einer Zelle liegen,
   bleiben unverändert.
3. Die Schnittpunkte werden aus den ursprünglichen `double`-Koordinaten
   berechnet, nicht aus bereits gerundeten `float32`-Zwischenwerten. Neue
   Vertices werden mit einer Weld-Toleranz von `1e-3` Einheiten gegen die
   Nachbarvertices desselben Polygons zusammengeführt; Normalen/Tangenten
   werden an der Schnittkante aus den Endwerten interpoliert und
   normalisiert, UVs linear interpoliert.
4. `EPS_CLIP = 1e-4` Einheiten (double) klassifiziert Vertexabstände zu
   einer Zellebene; Punkte innerhalb der Toleranz werden als „auf der
   Ebene“ behandelt. Ein Dreieck mit Fläche `< 1e-6` Quadrateinheiten nach
   dem Clipping wird verworfen; dadurch entstehende Lücken dürfen nur im
   Sub-Mikroeinheiten-Bereich liegen und werden im Seam-Test geprüft.
5. Die Zellzuordnung verwendet die kanonische Regel: Ein Vertex auf einer
   inneren Zellgrenze gehört zur Zelle mit dem größeren Index entlang der
   jeweiligen Achse (halboffenes Prinzip), damit keine doppelten Flächen auf
   der Grenze entstehen. Die Clipping-Schritte erzeugen die Randflächen
   trotzdem auf beiden Seiten, weil das Polygon beidseitig beschnitten wird;
   die kanonische Regel gilt für die Zuordnung punktförmiger/entarteter
   Elemente.

**Kollisionsgeometrie**

- **Triangle-Mesh-Collision:** genauso wie Render-Dreiecke clippen und
  triangulieren; Content-/Material-/Owner-Flags bleiben erhalten. Die
  Collision darf unabhängig von der Renderauflösung bereits vor dem Clipping
  trianguliert werden.
- **Konvexe Hull-/Brush-Collision:** Die konvexe Polyeder wird an jeder
  gekreuzten Zellebene in zwei konvexe Teile geschnitten (Halbraum-Split,
  neue Schnittfläche als Cap-Polygon). Die Rekursion endet, wenn der
  Restkörper vollständig in einer Zelle liegt oder sein Volumen unter
  `1e-4` Kubikeinheiten fällt. Jeder Teil behält Content-/Material-/Owner-ID
  und erhält eine gemeinsame Quell-/Brush-ID; an der Schnittfläche wird eine
  Cap-Fläche mit denselben Content-Flags erzeugt, damit die Kollision über
  die Zellgrenze lückenlos bleibt.
- Die Hull-Splitting-Routine darf nicht einfach Dreiecke in Hulls umwandeln
  und als Triangle-Mesh speichern, wenn die Kompaktheit/Präzision der
  Konvexform erhalten bleiben soll; der Konvex-Split ist Teil des
  Compiler-Arbeitspakets. Ein Fallback auf Triangle-Mesh-Collision ist für
  V1 zulässig, muss aber im Validator/Dump sichtbar sein.

**Patches/Kurven**

- Patches werden vor dem Clipping tesselliert (Abschnitt 3); die erzeugten
  Dreiecke werden wie Render-Dreiecke geclippt.
- Die optionale Quell-Kontrollstruktur (`PATC`) wird **nicht** zerschnitten.
  Sie wird als Ganzes in einem globalen `PATC`-Chunk oder in der Zelle des
  Patch-Ankers (z. B. Control-Point-0 oder AABB-Mitte) geführt und enthält
  einen Verweis auf die Owner-/Quell-ID. Die gerenderten Dreiecke dürfen in
  mehreren Zellen liegen.

### 1.4 Brush-Entities und bewegte Objekte

Bewegte Brush-Entities (`func_door`, `func_train`, rotierende Brush-Entities
usw.) dürfen **nicht** statisch in mehrere Zellen zerschnitten werden, weil
eine Bewegung die Teile sonst auseinanderreißen würde. Vorschlag:

- Statische Welt (`owner_id = 0`): zell-lokal, an Zellgrenzen geclippt.
- Geo-/Collision-Daten von Brush-Entities (`owner_id != 0`): als **intakte
  Objektgeometrie** in einem globalen `GEOM`-/`COLL`-Chunk mit
  `cell_id = UINT64_MAX` speichern; `owner_id` verweist auf die Entity.
  Optional kann als Streaming-Anker eine `anchor_cell_id` in der Entity
  stehen; die Geometrie selbst wird nicht zerschnitten.
- Der Loader prüft `CELL`-Bounds für zell-lokale Chunks. Globale
  Objektchunks werden separat über ihre eigenen Bounds validiert; dies ist
  der in REQ-CELL-006 vorgesehene, explizit deklarierte zellübergreifende
  Sonderfall.
- V1 lädt alle Zellen und Entities; die spätere Streaming-Stufe kann
  Entities anhand ihrer Ankerzelle zusammen mit der Zelle laden, ohne die
  Geometrie zu teilen.

### 1.5 Validierungs- und Testregeln

- Jede Zelle: Bounds endlich, `min <= max`, `local min >= 0`,
  `local max <= cell_size + EPS_CLIP`; keine Geometrie außerhalb der
  deklarierten Bounds (für zell-lokale Chunks).
- Jede Quell-ID/Owner-ID muss auflösbar sein; keine stillen Verluste beim
  Clipping (Dump zählt Quell-Dreiecke vor/nach Clipping und meldet
  verworfene Degenerate).
- Seam-Test: zwei benachbarte Zellen mit einer Wand, die die Grenze kreuzt,
  sowie eine gekrümmte Fläche über der Grenze; prüfen auf sichtbare Lücken,
  doppelte Flächen und korrekte Kollision/Traces über die Grenze.
- Numerische Toleranzen sind initiale Startwerte und werden im
  Compiler-Testbericht anhand von Seam-/Kollisionstests bestätigt oder
  angepasst.

## 2. Netzwerkkoordinaten für große Entities

### 2.1 Befund im bestehenden Engine-Protokoll

- `MSG_WriteCoord`/`MSG_ReadCoord` (`xash3d/engine/common/net_buffer.c:439`,
  `:756`) schreiben einen `short`. Standardmäßig ist das 1/8-Einheit mit
  einem Bereich von etwa ±4096; mit `ENGINE_WRITE_LARGE_COORD` wird auf
  ganze Einheiten gerundet und der Bereich steigt auf ±32767.
- PrimeXT aktiviert `ENGINE_WRITE_LARGE_COORD` in
  `server/physic.cpp:44-50`; die Client-Leseseite prüft dieses Feature in
  `client/parsemsg.cpp:143-148`. `entity_state_t.origin`/`edict_t.v.origin`
  bleiben `vec3_t` (`float`), das Protokoll ist `PROTOCOL_VERSION 49`.
- Damit sind große **statische** PXWM-Welten (±2^20) möglich, aber
  dynamische Entities können mit dem bestehenden Protokoll nicht ohne
  weiteres an Positionen außerhalb ±32767 (bzw. ±4096 bei 1/8-Präzision)
  repliziert werden.

### 2.2 Vorschlag: zell-lokale Netzwerkkoordinate (PXWM-Protokollerweiterung)

**Ziel:** Große Entity-Positionen ohne Genauigkeitsverlust, ohne globales
`double` im Paket und ohne stilles Clamping.

1. **Serverseitige Autorität:** Neue PXWM-Entities speichern ihre
   Weltposition intern als `double` (bzw. als `int64`-Weltkoordinate plus
   lokale Ableitung); bestehende `vec3_t`-Edicts bleiben für BSP30 und für
   Logik in lokalen Koordinaten nutzbar. Eine Adapterschicht
   (`world_transform`/`cell_transform`) rechnet zwischen Welt-`double`,
   Zellursprung + lokalem `float32` und dem bestehenden `vec3_t` um.
   Physik läuft zell-lokal (siehe ADR-001); Renderer nutzt zell-/kamerarelative
   Koordinaten.
2. **Netzwerkfeld für PXWM-Entities:** Statt einer globalen `short`-Koordinate
   werden drei Komponenten gesendet:
   - `grid_x`, `grid_y`, `grid_z`: drei signed 16-Bit-Rasterindizes der
     Zelle (V1 bei `cell_size = 4096`: ±256; 16 Bit reichen für ±32767
     Zellen), oder alternativ die gepackte `cell_id` als 64-Bit-Feld. Der
     Vorschlag ist das kompakte 3×16-Bit-Rasterindex-Feld, da `INFO`
     `grid_origin`/`cell_size` bereits kennt und der Client den Zellursprung
     daraus berechnen kann, auch wenn die Zelle (späteres Streaming) noch
     nicht geladen ist.
   - `local_x`, `local_y`, `local_z`: drei signed 16-Bit-Festkommawerte mit
     1/8-Einheit, **relativ zur Zellmitte** (`origin + cell_size/2`). Bei
     `cell_size = 4096` liegt der Wertebereich bei ±2048 Einheiten und damit
     exakt in ±16384 Schritten; das entspricht der Präzision des klassischen
     GoldSrc-Koordinatenpfads.
   - Paketgröße: 6 Byte Zellindex + 6 Byte lokale Koordinate = 12 Byte pro
     geänderter Entity (gegenüber 6 Byte heute; bei Delta-Encoding werden
     nur geänderte Felder übertragen). Eine alternative 64-Bit-`cell_id`
     wäre 8+6 = 14 Byte; die 3×16-Bit-Variante ist einfacher und deckt den
     V1-Rasterbereich vollständig ab.
3. **Interpolation und Zellwechsel:** Beim Empfang werden beide Stände in
   `double`-Weltkoordinaten rekonstruiert; interpoliert wird in
   Weltkoordinaten, nicht naiv zwischen lokalen Koordinaten
   unterschiedlicher Zellen. Beim Überschreiten einer Zellgrenze ändert der
   Server `grid_x/y/z`; der alte und neue Stand werden vor der Interpolation
   in dieselbe Weltbasis gebracht. Client-Prediction und Server-Trace nutzen
   dieselbe `cell_transform`-Hilfsfunktion.
4. **Protokoll-/Capability-Grenze:** Die Erweiterung ist ein neuer,
   negotiating Protokollpfad für PXWM (z. B. neues Delta-Feldset/Feature-Bit
   und neue Protokollversion oder ein explizit ausgehandeltes
   Client-Capability-Bit). Die bestehende `MSG_WriteCoord`-Bedeutung für
   BSP30 wird **nicht** verändert; alte Clients/Server erkennen die
   Capability nicht und lehnen PXWM-Karten mit großen dynamischen Entities
   mit klarer Meldung ab. BSP30 bleibt vollständig auf dem bisherigen Pfad.
5. **V1-Übergangsregel:** Solange die Protokollerweiterung nicht
   implementiert ist, gilt für PXWM-Karten im V1-Prototyp ein expliziter
   `network_range` (Vorschlag: ±32767 um `network_origin = (0,0,0)` bei
   `ENGINE_WRITE_LARGE_COORD`; alternativ der 1/8-Bereich, falls das Feature
   aus ist). Der Validator prüft initiale dynamische Entities gegen diesen
   Bereich und meldet Verstöße; die Laufzeit clampt nicht still, sondern
   verweigert den Spawn/Transfer mit Diagnose. Statische Welt, Licht und
   Kollision bleiben unabhängig davon bis ±2^20 nutzbar. **Umgesetzt (V1):**
   `pxwm::kNetworkRangeV1`/`ValidateWorld` (C++) und `PXWM_MetaLoad`
   (`pxwm_meta.c`, Engine-/Server-Ladepfad) lehnen Maps mit initialen
   ENTS-Records außerhalb ±32767 mit Diagnose ab (konservativ alle Entities;
   GEOM/WLGT/COLL bleiben unabhängig bis ±2^20); `pxwm_format_test` deckt
   Grenzwert, Überschreitung und den C-Metadatenpfad ab. Die Laufzeit
   verweigert außerdem Spawn (`DispatchSpawn`) und Netzwerk-Transfer
   (`AddToFullPack`) von Entities außerhalb des Bereichs mit Diagnose statt
   still zu clampen (`PXWM_ValidateNetworkOrigin`/`pxwm::IsWithinNetworkRangeV1`).
   Die vollständige Capability-/Protokollerweiterung bleibt offen.
6. **Tests:** Entity bei ±1.000.000 Einheiten, Bewegung über mehrere
   Zellgrenzen, Interpolation über eine Zellgrenze, 1/8-Quantisierung an
   Zellrändern, alter Client lehnt PXWM ab, BSP30-Protokoll unverändert.
   Zusätzlich ein Paket-/Bandbreitenvergleich (12 Byte vs. 6 Byte) und
   Roundtrip `double -> grid/local -> double` mit Fehlerbudget.

**Empfehlung:** Die zell-lokale Protokollerweiterung als Ziel umsetzen und
für V1 zunächst die explizite Übergangsgrenze validieren, damit der erste
vertikale Prototyp nicht an einer kompletten Netzwerkprotokoll-Migration
hängt. Die Formatfelder (`double`/Zellen) sind bereits dafür ausgelegt.

## 3. Kurventypen

### 3.1 Befund im bestehenden Compiler

`utils/pxcsg/map.cpp:1009` erkennt im `.map`-Parser nur `patchDef2` (plus
`terrainDef` als nicht unterstützt und `brushDef` für Radiant). `patch.cpp`
verarbeitet Kontrollgitter mit `MAX_PATCH_SIZE 32`, subdividiert mit
`PATCH_SUBDIVISION 8` und wandelt das Ergebnis in Dreiecks-Brushes um. Eine
Kontrollstruktur wird heute nicht im BSP gespeichert und ist nach dem
Kompilieren nicht mehr für den Editor verfügbar.

### 3.2 Vorschlag: V1 ausschließlich Bézier-Patches, NURBS später

**V1-Pflichttyp: `BEZIER_PATCH` (tensor-product Bézier surface).**

- Kontrollgitter mit `u_count × v_count` Kontrollpunkten; `u_count` und
  `v_count` jeweils 2..32 (dieselbe Obergrenze wie das bestehende
  `patch.cpp`). Der Grad ist `u_count - 1` bzw. `v_count - 1`; primär
  unterstützt und getestet werden 3×3 (quadratisch) und 4×4 (kubisch).
  Dreieckspatches werden als degenerate viereckige Patches mit
  zusammenfallenden Kontrollpunkten dargestellt.
- Der bestehende `patchDef2`-Import wird auf dieses Modell abgebildet
  (Kontrollpunkte, Material, Texturachsen/UV-Informationen); das
  bestehende Tessellierungsverhalten wird in das neue Backend übernommen
  bzw. deterministisch nachgebildet. Abweichende/alte Patchgrößen werden
  entweder exakt auf `BEZIER_PATCH` abgebildet oder mit klarer Meldung
  abgelehnt, nie still verworfen.
- Kanonische Renderdaten sind die tessellierten Dreiecke; `PATC` speichert
  die Kontrollstruktur optional für Editor/Validator/Re-Tessellierung. Die
  Kontrollpunkte werden in Weltkoordinaten als `double` gespeichert (nicht
  zerschnitten); die Render-Dreiecke werden in die Zellen geclippt.
- Tessellierung: adaptive Unterteilung mit maximaler Chord-Toleranz
  (Vorschlag: Default `0.25` Einheiten, pro Patch/global konfigurierbar),
  maximal 64 Segmente pro Kante und einer deterministischen Untergrenze von
  einem Segment; Auswertung in `double`. Normalen/Tangenten werden aus den
  partiellen Ableitungen der Bézierfläche berechnet, bei degenerierten
  Stellen aus der Nachbartessellierung/Face-Normalen ergänzt. UI-/UV-Daten:
  Material-ID und entweder UV pro Kontrollpunkt oder Texturachsen-Projektion
  werden mitgeführt; Render-Vertices erhalten interpoliert-bilineare bzw.
  projektive UVs.
- Stitching: gemeinsame Patch-Kanten werden über eine deterministische
  Randunterteilung und eine Weld-/Stitching-Toleranz (Vorschlag `0.01`
  Einheiten, wie im bestehenden `patch.cpp` als Startwert) wasserdicht
  gehalten; Seam-Tests sind Bestandteil der Abnahme.
- Validierung: Kontrollpunkte endlich, keine vollständig degenerierten
  Patches (Warnung/Fehler), `u_count/v_count` innerhalb der Grenzen,
  `tess_tolerance > 0`, resultierende Mesh-Bounds endlich; deterministische
  Ausgabe bei gleicher Eingabe/Version.

**Nicht in V1:**

- NURBS/beliebige rational gewichtete B-Spline-Flächen (benötigt Gewichte,
  Basisfunktionen, Trim-Loops);
- Trim-Kurven/Trim-Loops, implizite Flächen, Subdivision Surfaces;
- freie 3D-Polyline-/Spline-Pfade als Renderfläche (können als Entity-Pfad
  oder späterer neuer `PATC`-Kind folgen).

Diese können später als neue `PATC`-Art/Chunk-Version mit eigenem Feature-Bit
ergänzt werden, ohne V1 zu brechen. Ein neuer `PATC`-Kind muss von einem
V1-Leser als optional übersprungen werden können, während die tessellierte
Rendergeometrie bereits als Mesh vorhanden ist.

### 3.3 Warum Bézier zuerst?

- Deckt die vorhandenen `patchDef2`-Quellen und „gekrümmte Wände/Decken“
  direkt ab.
- Keine rationalen Gewichte/Trim-Logik nötig; de-Casteljau-/Bernstein-
  Auswertung ist numerisch gut beherrschbar und deterministisch testbar.
- Der Renderer sieht ausschließlich Dreiecke und bleibt frei von
  Kurven-Laufzeitcode; der Editor kann die Kontrollstruktur später trotzdem
  bearbeiten.
- NURBS/B-Splines bleiben als versionierte Erweiterung möglich, ohne die
  kanonischen Mesh-Daten zu ändern.

## 4. Lizenzfreigabe

### 4.1 Befund (keine Rechtsberatung)

- Im Root von PrimeXT-GM fehlt eine Top-Level-`LICENSE`/`COPYING`-Datei.
- Eine Quellcode-Inventur über 1026 getrackte C/C++/Header-Dateien
  (ohne Submodule/Assets) fand:
  - **641** Dateien mit `Valve LLC`-/Valve-Copyright-Hinweis,
  - **625** Dateien mit `Id Software`-/Id-Technology-Hinweis (Überlappung
    mit Valve),
  - **271** Dateien mit GPL-Text,
  - nur **7** Dateien mit SPDX-Kennung,
  - **17** Dateien mit sonstigem Copyright-Hinweis ohne diese Merkmale.
- Die Valve-LLC-Header enthalten u. a. den Satz „All other use, distribution,
  or modification is prohibited without written permission from Valve LLC“
  (z. B. `client/ammo.cpp`, `client/cdll_int.cpp`, `utils/pxcsg/qcsg.cpp`,
  `utils/common/bspfile.h`). Gleichzeitig steht der überwiegende Teil des
  Projekts unter GPLv3-or-later (z. B. `xash3d/engine/common/mod_bmodel.c`,
  `common/bsp_extdata.h`).
- Eine einfache GPL-`LICENSE`-Datei im Root würde die Rechtslage daher nicht
  klären, sondern könnte den Eindruck erwecken, alle Legacy-Dateien seien
  GPL-lizenziert. Das ist ohne Prüfung nicht haltbar.

### 4.2 Vorschlag: dreistufige Freigabe

**Stufe 1 – Sofort, ohne Relizenzierung (Projekt-Hygiene):**

1. `LICENSE` im Root anlegen, die ausdrücklich nur die **PrimeXT-eigenen
   Beiträge und neu angelegten Module** unter GPL-3.0-or-later stellt und
   auf die per-Datei-Rechte der Legacy-Dateien verweist (keine Behauptung,
   dass alle Dateien GPL seien).
2. `NOTICE`/`THIRD_PARTY_NOTICES.md` + `LICENSES/` anlegen und alle
   bestehenden Copyright-/Lizenzheader unverändert lassen. Neue Dateien
   erhalten SPDX-Header `GPL-3.0-or-later` und `Copyright (C) 2026 PrimeXT
   contributors`.
3. Eine maschinenlesbare Lizenzinventur (`license_manifest`/Doku-Tabelle)
   mit Pfad/Pattern, Ursprung, Lizenz, Weitergabepflichten und Status
   erstellen; mindestens:
   - PrimeXT-eigene GPL-Dateien,
   - Valve-/Id-abgeleitete Legacy-Dateien (separat markiert, nicht
     relizenziert),
   - Xash3D-FWGS (GPLv3; im Submodul),
   - HLAM (eigene Half-Life Asset Manager License + Qt5/OpenAL-Hinweise),
   - HammerTime (BSD-3-Clause; zurückgestellt),
   - Tracy (BSD-3-Clause), LZ4 (BSD-2-Clause), PhysX (NVIDIA-Lizenz),
     vcpkg-Direktabhängigkeiten (`fmt`, `imgui`, `cgltf`, `miniz`,
     `rapidjson`) sowie mitgelieferte Assets (Logos, WAVs, WADs, Fonts).
4. `scripts/stage_mod.sh`/Releasepakete so erweitern, dass die relevanten
   `LICENSE`-/`NOTICE`-Dateien und Third-Party-Hinweise mitgestaged werden
   (inkl. HLAM-Qt/OpenAL-Hinweise, LZ4-Attribution, PhysX-Hinweis,
   HammerTime-BSD bei späterem Staging).

**Stufe 2 – Release-Gate vor öffentlicher Verteilung:**

1. Juristische Prüfung der Valve-/Id-Legacy-Dateien durch den
   Rechteinhaber/Rechtsberatung. Bis dahin: **keine öffentliche
   Quell- oder Binärveröffentlichung** mit diesen Dateien bzw. nur nach
   ausdrücklicher Freigabe.
2. Entscheidung zwischen:
   - **Option A (empfohlen für kurzfristige Fortsetzung):** Legacy-Dateien
     unverändert lassen, Rechteklärung/Permission einholen; bis dahin nur
     interne Entwicklung; neue PXWM-Module vollständig eigenständig und
     GPL-3.0-or-later neu schreiben (kein Kopieren aus Valve-/Id-Dateien).
   - **Option B:** betroffene Legacy-Pfade (Client/Server/Tools/Loader), die
     für eine öffentliche GPL-Auslieferung gebraucht werden, durch
     Clean-Room-Neuimplementierungen ersetzen; sehr hoher Aufwand, nur wenn
     Option A scheitert.
   - **Option C (nicht empfohlen ohne Rechtsberatung):** getrennte
     Distribution von GPL- und Legacy-Teilen; wegen Linking/abgeleiteter
     Werke rechtlich riskant.
3. Erst nach dokumentierter Entscheidung die Root-`LICENSE`/Release-Pakete
   final freigeben.

**Stufe 3 – Laufende Regeln für den PXWM-Strang:**

- Neue Format-/Parser-/Writer-/Compiler-Module enthalten ausschließlich
  neuen Code (SPDX `GPL-3.0-or-later`, `Copyright (C) 2026 PrimeXT
  contributors`) und keine Kopien aus Valve-/Id-Dateien; die
  Formatspezifikation ist eigenständig formuliert.
- Bestehende Header in `utils/common`/`common`/`xash3d` werden nur additiv
  eingebunden, nicht umlizenziert; rechtliche Bewertung von Header-
  Einbindung/Strukturen bleibt Teil der Stufe 2.
- LZ4 (BSD-2-Clause) wird als Abhängigkeit mit Lizenztext/Attribution
  aufgenommen; Tracy-internes LZ4 bleibt unabhängig davon.
- CI-Check (optional): neue Quelldateien ohne SPDX-Header oder neue
  Binärdateien ohne Eintrag in `THIRD_PARTY_NOTICES` melden.

### 4.3 Konkreter erster Schritt für Phase 1

Vor Beginn der PXWM-Implementierung:

1. `LICENSE`, `NOTICE`, `THIRD_PARTY_NOTICES.md` und `LICENSES/` anlegen
   (Stufe 1),
2. die Inventur aus 4.1 als Tabelle in `THIRD_PARTY_NOTICES`/Doku
   festhalten,
3. die Rechtsfrage an den Nutzer/Rechteinhaber eskalieren und die
   Entscheidung A/B/C dokumentieren.

Bis zu dieser Klärung können Formatdokumente und eigenständige neue Module
entwickelt werden; die bestehende Legacy-Codebasis wird nicht verändert
und nicht neu lizenziert.

**Stand 22. Dezember 2026:** Stufe 1 ist umgesetzt (`LICENSE`, `NOTICE`,
`THIRD_PARTY_NOTICES.md`, `LICENSES/legacy_inventory.tsv`, Lizenztexte sowie
Staging in `scripts/stage_mod.sh`). Stufe 2 (Rechtsprüfung/Entscheidung
A/B/C) bleibt offen.

## 5. Zusammenfassung der Vorschläge

| Punkt | Vorschlag | Bestätigung nötig |
| --- | --- | --- |
| Zellraster | uniformes Raster, Default `4096`, Potenz von zwei 1024..32768, `grid_origin=0`, gepackte 21-Bit-Zell-IDs; Weltgrenze ±2^20 bleibt | Zellgröße/Rasterbestätigung |
| Clipping | statische Welt in `double` an Zellgrenzen clippen (Dreiecke per Sutherland-Hodgman, konvexe Hulls per Halbraum-Split); Toleranzen `1e-4`/`1e-3`; Brush-Entities und `PATC` intakt/global; `owner_id=0` vs. `!=0` | Clipping-Regeln/Toleranzen |
| Netzwerk große Entities | zell-lokale Erweiterung: 3×int16 Rasterindex + 3×int16 lokale Koordinate (1/8, relativ Zellmitte), `double`-Interpolation in Weltbasis; Capability/neue Protokollversion; V1-Übergangsgrenze ±32767 mit Validatorfehler statt Clamping | Protokollweg/Übergangsgrenze |
| Kurventypen | V1 nur tensor-product Bézier-Patches (`2..32` Kontrollpunkte pro Achse; primär 3×3/4×4), `PATC` optional, adaptive Tessellierung, Normale/Tangenten/UVs, deterministisches Stitching; NURBS/B-Spline/Trim später | V1-Umfang/Bézier |
| Lizenzfreigabe | Stufe 1 Root-`LICENSE` (nur PrimeXT-eigene Beiträge), `NOTICE`/Third-Party-Inventur, Staging von Notices; Stufe 2 juristische Klärung der 641 Valve-/625 Id-Hinweise und Entscheidung Permission/Clean-Room; neue PXWM-Module nur eigener GPL-Code | rechtliche Freigabe/Entscheidung A/B/C |
