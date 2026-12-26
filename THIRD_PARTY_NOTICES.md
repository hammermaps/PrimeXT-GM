# Third-Party Notices and License Inventory

Stand: 26. Dezember 2026. Dies ist eine technische Bestandsaufnahme, keine
Rechtsberatung. Maßgeblich sind die Copyright-/Lizenzhinweise in den einzelnen
Dateien und die Lizenztexte unter `LICENSES/`.

## 1. Scope

- `LICENSE` stellt ausschließlich die **PrimeXT-eigenen Beiträge und neu
  angelegten Module** unter GPL-3.0-or-later. Bestehende Dateien werden nicht
  umlizenziert.
- Legacy-Dateien mit Valve-LLC-/id-Software-Hinweisen bleiben unverändert und
  werden nicht als GPL deklariert. Vor öffentlicher Verteilung ist die
  Rechtsklärung gemäß `docs/new-map-format/open_point_proposals.md`
  (Abschnitt 4) erforderlich.
- Neue PXWM-Dateien (`common/worldformat/pxwm.h`, `pxwm.cpp`, Tool- und
  Testdateien) sind eigenständig neu geschrieben (SPDX
  `GPL-3.0-or-later`).

## 2. Automatisierte Inventur (Root-Repository)

Scan der mit `git ls-files` getrackten C/C++/Header-Dateien des Root-Repos
(`.c`, `.cc`, `.cpp`, `.cxx`, `.h`, `.hpp`, `.hh`, `.inl`; Submodule nicht
enthalten; Treffer in den ersten 20.000 Bytes je Datei):

| Merkmal | Anzahl |
| --- | ---: |
| untersuchte Quelldateien | 1186 |
| Valve-/Valve-LLC-Copyright-Hinweis | 652 |
| id-Software-/Id-Technology-Hinweis | 626 |
| Überschneidung Valve **und** Id | 623 |
| GPL-Hinweis | 300 |
| SPDX-Kennung | 7 |
| sonstiger Copyright-Hinweis | 171 |
| ohne erkannten Marker | 70 |

Die vollständige Pfadliste mit Markern liegt maschinenlesbar in
`LICENSES/legacy_inventory.tsv` (Spalten `path`, `markers`). Die Zahlen sind
eine heuristische Bestandsaufnahme und ersetzen keine juristische Prüfung.

## 3. Komponenten und Lizenzen

| Komponente / Pfad | Lizenz / Hinweis | Ablage |
| --- | --- | --- |
| PrimeXT-GM eigene Beiträge (neu) | GPL-3.0-or-later | `LICENSES/GPL-3.0-or-later.txt` |
| Legacy PrimeXT (Client/Server/Tools/Utils) | unterschiedliche Valve-/Id-/GPL-Hinweise je Datei; **nicht** relizenziert | `LICENSES/legacy_inventory.tsv`, Dateiköpfe |
| Xash3D FWGS (`xash3d/` Submodul, enthält `common/` und `engine/`) | GPLv3 (Submodul) | `xash3d/` |
| HLAM (`utils/hlam/` Submodul) | Half-Life Asset Manager License; Qt5/OpenAL-Runtime-Hinweise in HLAM-`LICENSE.md`/README | `mod/sdk/hlam/` beim Staging |
| HammerTime (`utils/hammertime/` Submodul) | BSD-3-Clause | `LICENSES/HammerTime-BSD-3-Clause.txt` |
| halflife-featureful (`external/halflife-featureful/` Submodul, Referenz, selbst nicht gebaut) | Half Life 1 SDK LICENSE (nur kostenlose Weitergabe) | `external/halflife-featureful/LICENSE` |
| Aus halflife-featureful portierter Code in `server/`, `client/`, `game_shared/` (wird gebaut) | Half Life 1 SDK LICENSE; neue Dateien mit `LicenseRef-Half-Life-1-SDK`, Portierungen in bestehende Dateien laut Git-Historie | `LICENSES/Half-Life-1-SDK.txt`, `CREDITS.md` |
| Opposing Force Updated (`external/halflife-op4-updated/` Submodul, nur Referenz, nicht gebaut) | Half Life 1 SDK LICENSE (nur kostenlose Weitergabe) | `external/halflife-op4-updated/LICENSE` |
| Tracy (`external/tracy/`) | BSD-3-Clause | `LICENSES/Tracy-BSD-3-Clause.txt` |
| LZ4 (vcpkg-Abhängigkeit, PXWM-Kompression) | BSD-2-Clause | `LICENSES/LZ4-BSD-2-Clause.txt` |
| PhysX (`physx` Feature, vcpkg) | NVIDIA PhysX License (vcpkg-Port) | `external/vcpkg/` bzw. vcpkg-Paket |
| vcpkg-Direktabhängigkeiten `fmt`, `imgui`, `cgltf`, `miniz`, `rapidjson` | jeweilige Upstream-Lizenzen (MIT/BSD/Apache-2.0 u. a.) | vcpkg-Manifest / Paket-Metadaten |
| Im Submodul/Assets enthaltene Fonts, WAVs, WADs, Logos | jeweilige Datei-/Asset-Hinweise | jeweilige Asset-Pfade |

LZ4 wird für `PXWM` als vcpkg-Basisdependency (`vcpkg.json`) eingebunden; die
Attribution wird mit gestaged. Das bereits in Tracy enthaltene LZ4 bleibt
davon unabhängig.

Ob der portierte SDK-Code und die GPL-Teile zusammen in einem Programm
weitergegeben werden dürfen, ist rechtlich nicht geklärt. Bis zu einer Klärung
gilt für solche Pakete mindestens: nur kostenlos, mit beiden Lizenztexten.

## 4. Staging

`scripts/stage_mod.sh` kopiert `LICENSE`, `NOTICE`, `THIRD_PARTY_NOTICES.md`
und `LICENSES/` in das gestagte Game-Verzeichnis (`mod/primext/`);
Tool-spezifische Lizenzen (HLAM, HammerTime, Tracy) werden beim Staging der
jeweiligen Werkzeuge mitgeführt. Release-Pakete müssen diese Dateien
mitführen.
