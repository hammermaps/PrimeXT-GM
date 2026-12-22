# Phase 1 – Anforderungen an das neue Kartenformat

Stand: 22. Dezember 2026. Grundlage ist die Bestandsaufnahme in
`docs/new-map-format/audit.md` (Phase 0). Diese Datei definiert die
Anforderungen an das neue Format und die dazugehörigen Werkzeuge. Die konkrete
Formatentscheidung steht in `format-proposal.md` und
`adr_001_cells_and_container.md`.

**HammerTime ist für diesen Phase-1-Schritt zurückgestellt**, weil der Editor
derzeit auf Linux umgebaut wird. Die Anforderungen an die Editor-Integration
sind deshalb nur als spätere, formatneutrale Randbedingung enthalten; ein
`editor-proposal.md` wird in diesem Schritt nicht erstellt. Der bestehende
Editor-Audit bleibt gültig.

Bestätigte Nutzerentscheidungen (22. Dezember 2026):

- Formatname/Magic/Dateiendung: **PXWM**, Magic `PXWM`, Endung `.pxwm`.
- Finaler Renderer ist **PrimeXT**; zusätzliche Renderer-/Schnittstellen können
  später additiv ergänzt werden.
- Chunk-Kompression: **LZ4** (LZ4-Blockformat, kein Frame-Format).

Prioritäten: **MUSS** = V1-Akzeptanz, **SOLL** = V1-Ziel mit dokumentierter
Ausnahme möglich, **KANN** = spätere Erweiterung.

## 1. Begriffe und Grundsätze

- **BSP30**: bestehendes Half-Life/Xash3D-Brushformat (`HLBSP_VERSION = 30`,
  optional XASH-Extra-Header v4, BSPX und `PXED`). Es bleibt unverändert.
- **PXWM**: neues Kartenformat (PrimeXT World Map). Der Name und die
  Dateiendung `.pxwm` sind in `format-proposal.md` begründet; sie ersetzen den
  Arbeitsnamen `BSPX2`.
- **Zelle (Cell)**: explizit identifizierte, räumlich begrenzte Einheit mit
  eigenem Satz von Render-, Kollisions- und optionalen Lichtdaten.
- **Weltmodell (`world_model_t`)**: engine-seitige, formatneutrale
  Repräsentation der geladenen Welt.
- **Quellenmaß**: 1 GoldSrc-Welteinheit; das Format definiert seine Einheit
  explizit und ändert die bestehende Spielskalierung nicht.

Grundsätze:

1. BSP30 bleibt ein eigener, vollständig unterstützter Legacy-Pfad. Neue Daten
   dürfen BSP30 nicht stillschweigend verändern oder alte Karten unlesbar
   machen.
2. Neue Fähigkeiten (Zellen, Meshes, Kurven, getrennte Kollision, große
   Koordinaten) werden im neuen Format gespeichert und nicht in BSP-Lumps
   hineingepresst.
3. Die Laufzeit verwendet ein gemeinsames engine-seitiges Weltmodell, statt
   Renderer, Kollision und Entities dauerhaft an BSP30-Strukturen zu binden.
4. Das Format ist für Windows- und Linux-x86_64-Builds identisch; die
   Serialisierung ist plattformunabhängig (explizit little-endian, keine
   nativen C-Struct-Abbilder).
5. Jede Grenze wird explizit definiert und validiert; „unbegrenzt“ ist keine
   zulässige Spezifikation.

## 2. Legacy-Kompatibilität

| ID | Priorität | Anforderung |
| --- | --- | --- |
| REQ-LEG-001 | MUSS | Existierende BSP30-Dateien (inkl. Q1/HL/XASH-Extension/PXED/BSPX-Pfade, die die Engine heute lädt) müssen auf allen unterstützten 64-Bit-Builds weiterhin mit unverändertem Ergebnis geladen werden. |
| REQ-LEG-002 | MUSS | Bestehende BSP30-Dateistrukturen, Versionskennungen, Lump-Indizes und Lump-Layouts werden nicht verändert. Neue Erweiterungen am BSP30-Pfad sind additive Detektion/Validierung, keine stillen Bedeutungsänderungen. |
| REQ-LEG-003 | MUSS | Der Standard-Ausgabemodus des bestehenden Map-Compilers bleibt BSP30. Ohne Formatoption müssen bestehende Buildskripte und `.map`-Fixtures weiterhin byte-/verhaltenskompatibel BSP30 erzeugen. |
| REQ-LEG-004 | MUSS | Das neue Format verwendet eine eigene Magic, Version und Dateiendung und wird von BSP30 eindeutig unterschieden. Die Erkennung darf die BSP30-Erkennung nicht verändern. |
| REQ-LEG-005 | MUSS | Ein Compilerlauf mit BSP30-Ziel, der neue, nicht darstellbare Quellfunktionen enthält, bricht mit einer verständlichen Fehlermeldung ab. Er darf Geometrie, Entities oder Flags nicht stillschweigend verwerfen. |

## 3. Formatidentität, Versionierung und Feature-Policy

| ID | Priorität | Anforderung |
| --- | --- | --- |
| REQ-FMT-001 | MUSS | Die Datei besitzt eine eigene Magic, `version_major`, `version_minor`, eine feste Header-/Directory-Struktur und Feature-Flags. |
| REQ-FMT-002 | MUSS | Major-Versionen sind inkompatibel. Innerhalb derselben Major-Version dürfen Minor-Versionen nur additive, optionale Daten einführen; ein älterer Leser muss unbekannte optionale Chunks/Features überspringen. |
| REQ-FMT-003 | MUSS | Unbekannte **erforderliche** Features oder Chunks müssen mit einer klaren Fehlermeldung abgelehnt werden. Unbekannte **optionale** Chunks müssen anhand ihrer Größen-/Offsetangaben sicher übersprungen werden. |
| REQ-FMT-004 | MUSS | Jeder Chunk trägt Typ, eigene Version, Flags, Besitzerzelle (oder global), Offset, gespeicherte/entspannte Größe und Prüfsumme. |
| REQ-FMT-005 | MUSS | Feature-Flags unterscheiden mindestens erforderliche und optionale Fähigkeiten. Eine Datei mit einem nicht unterstützten erforderlichen Feature gilt als nicht ladbar; optionale Features dürfen zu einem definierten Fallback führen. |
| REQ-FMT-006 | SOLL | Tools, die ein bestehendes PXWM bearbeiten (z. B. VIS-/Licht-Updates), erhalten unbekannte optionale Chunks oder lehnen eine In-Place-Bearbeitung mit Diagnose ab, statt sie zu verlieren. |

## 4. Container, Validierung und Sicherheit

| ID | Priorität | Anforderung |
| --- | --- | --- |
| REQ-SEC-001 | MUSS | Alle Offsets und Längen im Format sind explizit 64-Bit (`uint64`) und little-endian; alle Integertypen haben feste Breite. Die Serialisierung darf nicht von der nativen Struct-Anordnung, Compiler-Packing oder Host-Endianness abhängen. |
| REQ-SEC-002 | MUSS | Header, Chunk-Directory und jeder Chunk werden gegen Dateigröße, Überlauf, Überlappung, Ausrichtung, Mindestgrößen und gültige Typen/Versionen geprüft. Kein `memcpy` ungeprüfter Dateidaten in Engine-Strukturen. |
| REQ-SEC-003 | MUSS | Lese-Code prüft alle Zählwerte, Indexbereiche, String-Längen, Float-Finitheit, Normalen/Tangenten-Annahmen, Zell-IDs, Referenzen und Bounds, bevor Daten verwendet oder alloziert werden. Beschädigte Dateien dürfen Engine, Server, Client und Tools nicht zum Absturz bringen. |
| REQ-SEC-004 | MUSS | Jeder Chunk ist einzeln validierbar und optional einzeln komprimierbar. V1 verwendet dafür ausschließlich das **LZ4-Blockformat** (kein LZ4-Frame): `stored_size` enthält den LZ4-Block, `uncompressed_size` die exakte Zielgröße. Dekodierung erfolgt mit begrenztem Zielpuffer und sicherer Block-Dekodierung (`LZ4_decompress_safe` oder äquivalent), exakter Größenprüfung und CRC-Prüfung vor Nutzung. Unbekannte Codecs sind zu verwerfen (optionaler Chunk) bzw. abzulehnen (erforderlicher Chunk). |
| REQ-SEC-005 | MUSS | Der Validator liefert Chunk-Typ, Zelle, Dateioffset und einen maschinenlesbaren Fehlercode sowie eine verständliche Meldung. Die gleiche Validierungslogik wird von Tools und Engine genutzt bzw. durch Golden-/Fuzz-Tests abgeglichen. |
| REQ-SEC-006 | SOLL | Der Loader widersteht absichtlich fehlerhaften Dateien (abgeschnitten, übergroße Counts, Überlappungen, zyklische Referenzen, NaN/Inf, ungültige Strings, LZ4-Dekompressionsbomben/-fehler) in automatisierten Negativtests. |
| REQ-SEC-007 | MUSS | Datei- und Chunk-Größenlimits werden explizit dokumentiert und validiert. 64-Bit-Offsets bedeuten nicht unbegrenzten Speicherbedarf; der Loader setzt definierte Laufzeitgrenzen und lehnt Überschreitungen kontrolliert ab. |
| REQ-SEC-008 | MUSS | Die LZ4-Implementierung wird als explizite, gepinnte Abhängigkeit eingebunden (z. B. vcpkg-Port `lz4`, BSD-2-Clause; Adapter in Engine und Tools). Tracy-internes LZ4 (`external/tracy/...`) ist keine Formatabhängigkeit und darf nicht die einzige Decoderquelle sein. |

## 5. Zellen, Streaming und globale/lokale Daten

| ID | Priorität | Anforderung |
| --- | --- | --- |
| REQ-CELL-001 | MUSS | Die Welt besitzt explizite Zellen mit stabiler 64-Bit-ID, expliziten Bounds und einem lokalen Ursprung. Zell-IDs sind innerhalb der Datei eindeutig und unabhängig von der Array-Reihenfolge. |
| REQ-CELL-002 | MUSS | Jede Zelle enthält oder referenziert ihre eigenen Render-, Kollisions- und optionalen Lichtdaten; mindestens Render- und Kollisionsdaten sind pro Zelle unabhängig adressierbar. |
| REQ-CELL-003 | MUSS | Globale Daten (z. B. Materialbibliothek, Stringtabelle, globale Entities) und zell-lokale Daten sind im Format und in der Laufzeitstruktur unterscheidbar. Zell-lokale Chunks tragen die Besitzerzell-ID; globale Chunks sind als global markiert. |
| REQ-CELL-004 | MUSS | V1-Loader dürfen alle Zellen vollständig laden. Die Datenspeicherung muss aber selektives Laden/Entladen einzelner Zellen über Zell-ID und Offset/Tabelle ermöglichen, ohne das Format zu ändern oder globale Daten zu duplizieren. |
| REQ-CELL-005 | MUSS | Ein Compilerlauf teilt die Welt reproduzierbar in Zellen auf; Zellgrenzen dürfen Objekte nicht unbemerkt zerschneiden. Wenn Geometrie oder Kollision an einer Zellgrenze geteilt wird, geschieht dies deterministisch und unter Erhalt einer Quell-/Objektzuordnung (mindestens Diagnose-ID). |
| REQ-CELL-006 | MUSS | Zell-Bounds und lokale Daten müssen konsistent sein: Jeder Render-/Kollisionsdatensatz liegt innerhalb der deklarierten Zell-Bounds (oder ist als expliziter zellübergreifender Sonderfall deklariert und validierbar). |
| REQ-CELL-007 | SOLL | Nachbarschaft/Übergangsinformationen können optional gespeichert werden; der Loader muss auch ohne sie korrekt funktionieren. |
| REQ-CELL-008 | MUSS | Zell-IDs und Zell-Bounds werden im Validator geprüft; doppelte IDs, ungültige Bounds (NaN, min > max) und fehlende Referenzen sind Fehler. |

Die konkrete Container- und Zellentscheidung wird in
`adr_001_cells_and_container.md` festgehalten.

## 6. Geometrie, Kurven und Bounds

| ID | Priorität | Anforderung |
| --- | --- | --- |
| REQ-GEO-001 | MUSS | Sichtbare Geometrie kann mindestens als indizierte Triangle-Meshes gespeichert werden; Positionen, Normalen, Tangenten (optional), UV-Kanäle, Materialzuordnung und Bounds sind definiert. |
| REQ-GEO-002 | MUSS | Brush-Geometrie (konvexe Brush-Faces) kann als sichtbare Geometrie dargestellt und in das Mesh-Backend überführt werden. Die Brush-Herkunft bleibt für Validierung/Quellzuordnung nachvollziehbar. |
| REQ-GEO-003 | MUSS | Glatte Kurven/Patches (z. B. Bézier-/Spline-Flächen) können gespeichert und dargestellt werden. Der Compiler darf sie deterministisch in Meshes tessellieren; die Kontrollstruktur darf optional als Quellmetadatum erhalten bleiben, darf aber für das Laden der V1-Rendergeometrie nicht erforderlich sein. |
| REQ-GEO-004 | MUSS | Tessellierungsparameter/Toleranzen sind explizit; wiederholte Compilerläufe mit denselben Eingaben erzeugen identische Topologie/Geometrie (deterministisch, plattformunabhängig). |
| REQ-GEO-005 | MUSS | Geometrieindizes sind mindestens 32 Bit; Vertex-/Indexanzahlen pro Chunk werden validiert. 64-Bit-Dateioffsets und 32-Bit-Indizes werden nicht verwechselt. |
| REQ-GEO-006 | MUSS | Jede Mesh-/Collision-Gruppe besitzt endliche, geprüfte Bounds; NaN/Inf, degenerierte Dreiecke und ungültige Indizes werden mindestens im Validator gemeldet. |
| REQ-GEO-007 | KANN | LODs, zusätzliche Vertexattribute und Mesh-Import-Metadaten können als optionale, versionierte Daten vorgesehen werden; V1 muss ohne sie korrekt rendern. |
| REQ-GEO-008 | SOLL | Die Geometrie-Repräsentation erlaubt getrennte Optimierung von Render- und Kollisionsgeometrie (keine erzwungene 1:1-Kopie). |

## 7. Kollision und Physik

| ID | Priorität | Anforderung |
| --- | --- | --- |
| REQ-COL-001 | MUSS | Sichtbare Geometrie und Kollisionsgeometrie werden getrennt gespeichert. Kollision ist ohne PhysX-Bibliothek ladbar und auswertbar. |
| REQ-COL-002 | MUSS | V1 unterstützt mindestens konvexe Kollisionskörper (Brush-Hulls) und Triangle-Mesh-Kollision; beide sind pro Zelle adressierbar und enthalten Material-/Content-Referenzen. |
| REQ-COL-003 | MUSS | Kollisionsdaten sind unabhängig von Render-Tessellierung und Render-Flags (z. B. Wasser/Sky) definiert; Content-/Solid-Semantik ist explizit, nicht aus Renderflächen geraten. |
| REQ-COL-004 | MUSS | Statische Weltkollision ist auf Client und Server aus denselben Formatdaten konsistent; bewegte Brush-Entities und dynamische Entity-Kollision können an das Engine-/PhysX-Backend angebunden werden. |
| REQ-COL-005 | MUSS | Kollisionsformen an Zellgrenzen müssen korrekt behandelt werden (deterministisches Splitten oder eindeutig definierte zellübergreifende Referenz), sodass Traces über Zellgrenzen dieselbe Geometrie sehen. |
| REQ-COL-006 | SOLL | Ein PhysX-Cache (sofern vorhanden) enthält einen Format-/Geometrie-Hash im Schlüssel oder wird bei Format-/Geometrieänderung sicher invalidiert; veraltete Kollisionsdaten dürfen nicht weiterverwendet werden. |
| REQ-COL-007 | MUSS | Das Format erlaubt beliebige große Zellursprünge; die Laufzeit muss Kollisionsabfragen in lokalen Zellkoordinaten oder mit klarer Verschiebung durchführen, ohne den aktuellen PhysX-Sanity-Bereich stillschweigend zu verletzen. |

## 8. Materialien, Licht und Schatten

| ID | Priorität | Anforderung |
| --- | --- | --- |
| REQ-MAT-001 | MUSS | Materialien besitzen stabile IDs, Namen und definierte Eigenschaften (mindestens Basistextur/Materialpfad, Shader-/Oberflächenflags, UV-Bezug). Namensauflösung bleibt kompatibel zur bestehenden case-insensitiven Projektsuche. |
| REQ-MAT-002 | MUSS | Materialreferenzen sind prüfbar; fehlende Assets führen zu einer diagnostizierbaren Meldung/Validatorwarnung statt zu stillem Fallback ohne Hinweis. Ein dokumentierter Runtime-Fallback ist erlaubt. |
| REQ-LGT-001 | MUSS | Statische Beleuchtung kann pro Zelle/Geometrie gespeichert und zugeordnet werden. V1 unterstützt mindestens LDR-Lightmaps; fehlende Lichtdaten müssen zu einem klaren Unlit-/Fallback-Verhalten führen. |
| REQ-LGT-002 | SOLL | HDR-Lightmaps (und ggf. Lichtproben) sind optionale, versionierte Features. Ohne HDR-Unterstützung bleibt die LDR-Darstellung funktionsfähig. |
| REQ-LGT-003 | MUSS | Dynamische Licht-Metadaten (Typ, Position, Farbe, Intensität, Reichweite, Schatten-/Style-Informationen soweit relevant) können gespeichert bzw. über Entities referenziert werden; statische Weltlichter und dynamische Lichter sind unterscheidbar. |
| REQ-LGT-004 | MUSS | Lichtdaten sind pro Chunk/Zelle unabhängig validierbar (Größe, Format, Indexbereiche, Finitheit, Farbwerte). Schattenfähigkeiten und Renderer-Fallbacks werden dokumentiert; kein Renderer darf stillschweigend ein anderes Lichtverhalten vortäuschen. |
| REQ-LGT-005 | SOLL | Bestehende PrimeXT-Material-/Lichtpfade werden über das gemeinsame Weltmodell angebunden, soweit ihre Datenmodelle das zulassen; eine Wiederverwendung von BSP30-PVS- oder Light-Bake-Strukturen wird nicht ohne Adapter/Prüfung angenommen. |

## 9. Entities, Netzwerk und Koordinaten

| ID | Priorität | Anforderung |
| --- | --- | --- |
| REQ-ENT-001 | MUSS | Entities werden mit stabiler ID, Classname, Key-/Value-Paaren und Transform gespeichert; globale und zell-lokale Entities sind unterscheidbar. |
| REQ-ENT-002 | MUSS | Entity-Strings sind klar kodiert (UTF-8, begrenzte Länge, keine stillen Abschneidungen) und werden validiert. |
| REQ-ENT-003 | MUSS | Brush-Entities können ihre Render- und Kollisionsdaten referenzieren; die Zuordnung bleibt beim Zell-Splitting erhalten. |
| REQ-ENT-004 | MUSS | Weltkoordinaten werden verlustarm gespeichert (Zellursprung + lokale Koordinaten bzw. `double` für globale Entities). Die Laufzeit definiert explizit, wie diese Koordinaten in Render-, Physik- und Netzwerkpfade überführt werden. |
| REQ-ENT-005 | MUSS | Bestehende Netzwerk-/Entity-Grenzen werden nicht verschwiegen: Wo das aktuelle Protokoll (Float-/Quantisierungsgrenzen) große Koordinaten nicht trägt, wird dies als Limit dokumentiert und im Loader/Validator bzw. Spawnpfad kontrolliert behandelt. Volle Netzwerk-Unterstützung für beliebig weit entfernte dynamische Entities ist ein eigener Arbeitspunkt; sie darf nicht durch stilles Clamping vorgetäuscht werden. |
| REQ-ENT-006 | SOLL | Entity-IDs bleiben bei deterministischen Compilerläufen reproduzierbar; globale Entities und Zellzuordnung sind im Dump/Validator sichtbar. |

## 10. Gemeinsames Engine-Weltmodell und Laufzeitintegration

| ID | Priorität | Anforderung |
| --- | --- | --- |
| REQ-ENG-001 | MUSS | Engine-seitig wird ein gemeinsames, formatneutrales Weltmodell für Geometrie, Materialien, Kollisionsbereiche, Entities, Zellen und Lichtdaten definiert. BSP30- und PXWM-Loader liefern in dieses Modell bzw. in eine klar dokumentierte Übergangsschicht. |
| REQ-ENG-002 | MUSS | Rendering, Kollision und Entities werden für das neue Format nicht dauerhaft an BSP30-Lumpstrukturen (`dheader_t`, `dface_t`, `msurface_t`-Layouts usw.) gebunden. Neue Renderer-/Server-Pfade konsumieren das gemeinsame Modell oder eine explizite Adapter-API. |
| REQ-ENG-003 | MUSS | Die PXWM-Erkennung wird additiv in den Modell-Dispatcher eingebunden. Der bestehende BSP30-Loader und seine Aufrufkette bleiben für BSP30 unverändert. |
| REQ-ENG-004 | MUSS | Der Client-/Renderer-Zugriff erfolgt weiterhin über die dokumentierte C-API-Grenze (`client/render_api/`-Callbacks bzw. Tabellen), nicht über neue direkte Includes oder Externs. |
| REQ-ENG-005 | MUSS | Der finale Renderer für PXWM ist **PrimeXT**; seine PXWM-Unterstützung ist verpflichtend. Weitere Renderer-/Schnittstellen können später additiv ergänzt werden. Renderer ohne PXWM-Adapter werden bis dahin ausdrücklich gesperrt oder mit klarer Meldung abgelehnt; es gibt keine stille BSP30-Fallbackdarstellung. |
| REQ-ENG-006 | MUSS | Der V1-Loader validiert die gesamte Datei bzw. alle geladenen Zellen, bevor Laufzeitdaten sichtbar werden; ein Fehler in einer erforderlichen Zelle/Chunk verhindert ein inkonsistentes Teil-Laden. |
| REQ-ENG-007 | SOLL | Laufzeitstrukturen erlauben späteres selektives Laden/Entladen von Zellen über Zell-IDs, ohne die öffentliche Spiel-API zu brechen. |
| REQ-ENG-008 | MUSS | Die Koordinaten-/Origin-Strategie ist in `adr_001_cells_and_container.md` festgehalten und wird in Render-, Physik-, Entity- und Trace-Code nachvollziehbar angewendet. |

## 11. Map-Compiler und Werkzeuge

| ID | Priorität | Anforderung |
| --- | --- | --- |
| REQ-TOOL-001 | MUSS | Der bestehende PrimeXT-Compiler (`pxcsg`, `pxbsp`, `pxvis`, `pxrad`) wird um ein neues Ausgabe-Backend erweitert; die gemeinsame Quellkarte bleibt nutzbar. Es entsteht kein dauerhaft getrennter, unabhängiger Kartencompiler mit driftender Parse-Logik. |
| REQ-TOOL-002 | MUSS | Ein expliziter Format-Schalter wählt BSP30 oder PXWM. Ohne Schalter bleibt BSP30 der Standard; Ausgabedateiname/Endung passen zum Ziel und überschreiben keine BSP30-Ausgabe. |
| REQ-TOOL-003 | MUSS | Gemeinsame Stufen (Map-Parsing, Entity-Aufbereitung, Geometrie-/Materialaufbereitung, soweit sinnvoll) werden geteilt; Header-, Index-, Zell- und Serialisierungslogik liegen in getrennten Output-Backends. |
| REQ-TOOL-004 | MUSS | Neue Quellfunktionen (Meshes, Kurven, getrennte Kollision, Zellen usw.) werden bei BSP30-Ziel mit klarer Fehlermeldung abgewiesen, sofern sie nicht verlustfrei auf BSP30 abbildbar sind. Keine stille Konvertierung. |
| REQ-TOOL-005 | MUSS | PXWM-Compilerstufen prüfen Format-Magic/Version an jedem Eingabepunkt und verarbeiten keine BSP30-Strukturen als verstecktes Zwischenformat. |
| REQ-TOOL-006 | MUSS | `pxcsg`, `pxbsp`, `pxvis`, `pxrad` erhalten definierte PXWM-Aufgaben: Geometrie/Zellen erzeugen, Zell-Partitionierung/Bounds prüfen, optionale Zell-/Cluster-Sichtbarkeit berechnen und statische Beleuchtung backen. Welche Stufe was schreibt, wird dokumentiert; VIS-/Light-Bake-Code wird nicht ungeprüft aus BSP30 übernommen. |
| REQ-TOOL-007 | MUSS | Eine Fixture-Map wird ohne Flag als BSP30 (Golden-Vergleich) und mit PXWM-Flag als PXWM gebaut; beide Ergebnisse werden vom passenden Validator/Loader geprüft. |
| REQ-TOOL-008 | MUSS | Ein Diagnose-/Validatorwerkzeug (KANN zunächst als Modus eines bestehenden Tools beginnen) druckt Header/Version/Features, Chunks, Zellen, Bounds, Materialien und Fehler/Warnungen. Es ist für Windows und Linux baut- und nutzbar. |
| REQ-TOOL-009 | SOLL | Die Tool-Ausgabe ist wiederholbar/deterministisch und enthält Formatversion, Compiler-Version/Build-Info und Feature-Flags; Fehler liefern Exitcode != 0 und Kontext (Datei, Chunk, Zelle, Offset). |

## 12. Editor (HammerTime) – zurückgestellt

Die vollständige Editorintegration ist ausdrücklich nicht Teil dieses
Phase-1-Schritts. Für das Format gelten nur diese Randbedingungen:

| ID | Priorität | Anforderung |
| --- | --- | --- |
| REQ-ED-001 | MUSS | Die Formatspezifikation bleibt sprachneutral genug für einen späteren C#-Provider; Header/Chunks/Zellen/Featureflags sind eindeutig dokumentiert und durch Golden Tests belegbar. |
| REQ-ED-002 | MUSS | Das neue Format wird nicht in BSP30-Lumps gezwungen; spätere Editor-Datenmodelle für Meshes, Kurven, Zellen und getrennte Kollision werden durch die Struktur unterstützt. |
| REQ-ED-003 | MUSS | Die bestehende BSP30-/Legacy-GoldSrc-Editorfunktion bleibt von Formatänderungen unberührt, sobald die Editorintegration wieder aufgenommen wird. |

## 13. Plattform-, 64-Bit- und Build-Anforderungen

| ID | Priorität | Anforderung |
| --- | --- | --- |
| REQ-PLAT-001 | MUSS | Engine, Map-Compiler, Validator und Hilfswerkzeuge bauen und laufen auf Windows x86_64 und Linux x86_64. |
| REQ-PLAT-002 | MUSS | Alle offiziellen Builds, CI-Jobs und Releasepakete für den neuen Formatstrang sind ausschließlich 64-Bit; 32-Bit-Ziele/Kompatibilitätspfade werden nicht neu eingeführt. Bestehende 32-Bit-Reste werden gemäß Audit entfernt. |
| REQ-PLAT-003 | MUSS | Formatcode verwendet keine Pointer-/Integer-Casts als Persistenzdarstellung; alle On-Disk-Typen sind explizit. |
| REQ-PLAT-004 | SOLL | CI prüft Windows x86_64 und Linux x86_64 für Build und Tests; ARM64 ist ein zusätzliches Ziel und gilt erst nach erfolgreichem Build-/Laufzeittest als unterstützt. |

## 14. Test- und Verifikationsanforderungen

| ID | Priorität | Anforderung |
| --- | --- | --- |
| REQ-TST-001 | MUSS | Unit-Tests für den Containerparser: gültige Dateien, abgeschnittene Header/Chunks, falsche Magic/Version, Overflow, Überlappung, ungültige Ausrichtung, unbekannte optionale/erforderliche Chunks, ungültige Features, kaputte Strings/Indizes/Floats sowie LZ4-Blockfehler (falsche Zielgröße, beschädigte Sequenzen, Dekompressionsbomben). |
| REQ-TST-002 | MUSS | Golden-Tests für BSP30: bestehende `.map`-Fixture ohne Format-Flag erzeugt weiterhin erwartetes BSP30; PXWM-Fixture mit Flag erzeugt deterministisches PXWM, das der Validator akzeptiert. |
| REQ-TST-003 | MUSS | Ein Testlauf mit ungültigem Formatflag oder mit für BSP30 nicht unterstützten PXWM-Features endet mit nicht-null Exitcode und klarer Diagnose; es entstehen keine stillen Teil-Ausgaben. |
| REQ-TST-004 | MUSS | Prototyp-/Integrationstest: eine deterministische Testkarte mit mindestens zwei Zellen, Brush-/Mesh-Geometrie, glatter/runder Fläche, mindestens zwei Materialien, separater Kollision und einer dynamischen Lichtquelle wird geladen, gerendert und kollidiert; Nachbarzellen und Zellgrenzen werden geprüft. |
| REQ-TST-005 | MUSS | Stress-/Größentest mit vielen Vertices/Indizes, großen 64-Bit-Offsets (mindestens mehrere GiB theorethisch adressierbar bzw. mit großen Lücken simuliert), vielen Zellen und Grenzwerten belegt kontrolliertes Verhalten ohne unkontrollierten Speicherverbrauch. |
| REQ-TST-006 | SOLL | Fuzz-/Negativlauf des Parsers (z. B. Corpus-basiert) und dokumentierte Laufzeitbudgets; Ergebnisse werden im Testbericht festgehalten. |
| REQ-TST-007 | MUSS | Testmatrix/Bericht nennt tatsächlich ausgeführte Plattformen, Buildkonfigurationen und Grenzen (z. B. „Windows-Build in Linux-Umgebung nicht möglich“); nicht ausgeführte Tests werden ausdrücklich als solche gekennzeichnet. |

## 15. Offene Punkte, die vor einem Format-Freeze zu bestätigen sind

Bestätigt sind bereits: Formatname/Magic/Endung (`PXWM`/`.pxwm`), finaler
Renderer (PrimeXT, spätere Schnittstellen additiv) und Kompression (LZ4-Block).
Konkrete Umsetzungsvorschläge für die verbleibenden Punkte stehen in
`open_point_proposals.md`.

1. **Zellraster:** V1 verwendet ein uniformes Raster; vorgeschlagen ist
   `cell_size = 4096` (Potenz von zwei, 1024..32768), `grid_origin = 0` und
   gepackte 21-Bit-Zell-IDs (siehe `open_point_proposals.md`); Aufteilungs-/
   Clippingregeln sind vor der Compiler-Implementierung zu bestätigen.
2. **Große Netzwerkkoordinaten:** V1-Format und Servermodell unterstützen
   globale Koordinaten; die Abbildung auf das bestehende Netzwerkprotokoll für
   weit entfernte dynamische Entities ist als separater Arbeitspunkt zu
   bestätigen (siehe REQ-ENT-005 und `open_point_proposals.md`).
3. **LZ4-Umsetzung:** Die Einbindung als gepinnte Abhängigkeit (`lz4`-Port oder
   gleichwertige Quelle) sowie Kompressionslevel, Mindestgröße und
   Determinismus-/Golden-Teststrategie sind vor der Implementierung
   festzulegen. Das Format selbst ist auf LZ4-Block festgelegt.
4. **Kurvenumfang:** V1 speichert tessellierte Render-Meshes zwingend und
   optionale Quell-Kontrollstrukturen; vorgeschlagen sind tensor-product
   Bézier-Patches (primär 3×3/4×4), NURBS/B-Spline/Trim später (siehe
   `open_point_proposals.md`); Umfang vor Compiler-Implementierung bestätigen.
5. **Rechtliches:** Die ungeklärte Root-Lizenzlage und die Valve-Legacy-Hinweise
   aus Phase 0 bleiben eine Freigabebedingung für Veröffentlichung und für das
   Kopieren von Code in neue Module; die LZ4-Lizenz (BSD-2-Clause) und
   Third-Party-Notices sind aufzunehmen. Der dreistufige Vorschlag steht in
   `open_point_proposals.md`.

## 16. Abnahmekriterien für Phase 1

Phase 1 gilt als abgeschlossen, wenn:

- diese Anforderungen und `format-proposal.md` die oben genannten Punkte
  abdecken,
- der Variantenvergleich und die Zell-/Streamingentscheidung als ADR
  dokumentiert sind,
- Name/Magic/Endung, Header-/Chunk-Grundstruktur, Zell-/Koordinatenmodell,
  Kollisions-/Geometrie-/Licht-/Entity-Struktur und Compiler-Schnittstelle
  eindeutig beschrieben sind,
- offene Punkte und Annahmen klar markiert sind und
- keine Implementierung/Bytstruktur als „eingefroren“ ausgegeben wird, bevor
  die offenen Entscheidungen bestätigt wurden. Insbesondere wird in Phase 1
  noch kein Parser-/Writer-Code geschrieben.
