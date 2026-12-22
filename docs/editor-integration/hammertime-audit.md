# Phase 0 – HammerTime-Editor-Audit

Stand: 22. Dezember 2026. Begleitdokument zu
`docs/new-map-format/audit.md`. Untersuchungsgegenstand ist das Submodul
`utils/hammertime` (HammerTime, ein Sledge-Fork) als primärer Ziel-Editor für
das geplante Kartenformat.

## 1. Geprüfter Stand und Verifikation

| Punkt | Wert |
| --- | --- |
| Repository | `utils/hammertime` (Submodul von `https://github.com/hammermaps/hammertime.git`) |
| Revision | `07ab695fc6dcfcfa459a874716fee8cbcd151fdd`, Branch `master` |
| Arbeitsbaum | Schmutzig, 20 geänderte Dateien; untracked: `HammerTime.Desktop/`, `global.json`, `Directory.Build.props`, `.github/workflows/dotnet-build-linux.yml`. Die Änderungen sind lokale Portierungsarbeiten (TFM-Umstellung, .NET-10-Retargeting, Avalonia-Host, Linux-Workflow). |
| Werkzeuge | `dotnet 10.0.116` innerhalb des Submoduls (global `dotnet --version` 11.0.101; `global.json`: SDK `10.0.100`, `rollForward: latestMinor`), Linux x64. |
| Codeumfang | 17 Projekte, 942 C#-Dateien; 12 Projekte `net10.0-windows`, 5 `net10.0`; 4 Projekte mit `UseWindowsForms=true`. |
| Tests | Kein Testprojekt, keine xUnit-/NUnit-/MSTest-Referenzen und keine automatisierten UI-/Format-Tests im Submodul gefunden. Verifikation erfolgt über Build und manuellen Start. |
| Lizenz | BSD-3-Clause (`LICENSE`). |

### 1.1 Ausgeführte Builds

Im Verzeichnis `utils/hammertime`:

| Befehl | Ergebnis |
| --- | --- |
| `dotnet build HammerTime.Desktop/HammerTime.Desktop.csproj -c Release --no-restore -v:minimal` | **Exit 0**, 0 Warnungen, 0 Fehler. |
| `dotnet build HammerTime.sln -c Release -p:Platform=x64 -p:EnableWindowsTargeting=true --no-restore -v:minimal` | **Exit 0**, 0 Fehler, 273 Warnungen (überwiegend `MSB3243`/`MSB3245`-Legacy-Referenzen und WinForms-Designer-Warnungen). |

Nicht ausgeführt: Windows-Build/Run der WinForms-Anwendung (Linux-Umgebung),
`dotnet test` (keine Tests vorhanden), GUI-Interaktionstest der Avalonia-App.

## 2. Kurzfazit

HammerTime ist als Editorbasis geeignet, aber der aktuelle Stand ist **noch
kein plattformneutraler 64-Bit-Editor**:

- Die Domänen-, Datei- und Compiler-Schicht (`Sledge.BspEditor`,
  `Sledge.Common`, `Sledge.DataStructures`, `Sledge.FileSystem`,
  `Sledge.Providers`, `HammerTime.GoldSource`) ist ausreichend modular und
  größtenteils plattformneutral nutzbar.
- Die bestehende Oberfläche (`Sledge.Shell`, `Sledge.Editor`,
  `Sledge.QuickForms`), das 3D-Rendering (`Sledge.Rendering`,
  `Sledge.BspEditor.Rendering` mit SharpDX/D3D11 und `UseWindowsForms`) sowie
  der Compile-Ablauf enthalten harte Windows-Abhängigkeiten
  (`System.Windows.Forms`, `MessageBox`, `cmd.exe`, `D3D11`, 32-Bit-cimgui).
- Der bereits begonnene Avalonia-Host `HammerTime.Desktop` (`net10.0`,
  Avalonia 12.2.2, Veldrid 4.9.0) baut unter Linux und ist der plausible
  Paritätspfad. Er ist derzeit nur eine Hülle mit einem Vier-Sichten-
  Staging-Probe und einem BSP-Öffnen-Pfad; Bearbeitung, Texturen, Perspektive,
  andere Kartenformate und der vollständige Dokument-Workflow fehlen
  ausweislich `HammerTime.Desktop/README.md`.
- Die Provider-Schnittstelle `IBspSourceProvider` und das Map-Objektmodell sind
  erweiterbar. Ein neues Format kann als eigener Provider und/oder als
  BSP-Dateiformat-Adapter angebunden werden; die Compiler-Pipeline kann über
  `Batch`/`CompileSpecification` erweitert werden.
- **32-Bit-Reste** sind allgegenwärtig: x86-Konfigurationen in der Solution,
  `PlatformTarget x86` in mehreren Projekten, `cimgui_x86.dll` im
  Editor-Projekt, x86-Matrix in den Windows-Workflows und x86-Installer.
  Diese müssen vor einer gemeinsamen 64-Bit-Only-Release entfernt werden.

**Empfohlene Integrationsentscheidung für Phase 1:** HammerTime bleibt ein
eigenständiges Submodul (kein Vendoring in PrimeXT). Die Integration erfolgt
über einen neuen, versionierten `IBspSourceProvider` für das neue Format sowie
einen Compile-Schritt/Adapter für die `px*`-Werkzeuge. Die Plattformstrategie
ist der Avalonia-Host (`HammerTime.Desktop`) als einziger 64-Bit-Zielhost; die
WinForms-Oberfläche bleibt Übergangslösung und wird nicht zum Träger des neuen
Formats gemacht. Format-/Provider-Code muss in `net10.0`-Bibliotheken ohne
`System.Windows.Forms`/D3D11-Abhängigkeit liegen, damit er vom Avalonia-Host
und von Tests genutzt werden kann.

## 3. Projekt- und Schichtübersicht

| Projekt | TFM | Rolle | Plattformstand |
| --- | --- | --- | --- |
| `Sledge.DataStructures` | `net10.0` | Mathematik (`Vector3`, `Plane`, `Box`), Geometrie, Farben | portabel; enthält aber x86-`PlatformTarget`-Konfigurationen |
| `Sledge.Common` | `net10.0` | MEF-/Shell-Infrastruktur, Serialisierung, Events (`LogicAndTrick.Oy`), Übersetzungen, `System.Drawing.Common` | überwiegend portabel; MEF-Scan über `ValidAssembliesInDirectoryContainer`; einige Windows-nahe APIs |
| `Sledge.FileSystem` | `net10.0` | `IFile`/`NativeFile`/`VirtualFile`, Verzeichnis- und Archivzugriff | portabel |
| `Sledge.Packages` | `net10.0` | Paket-/Dependency-Auflösung für Erweiterungen | portabel |
| `Sledge.Providers` | `net10.0-windows` | FGD-, Textur- (WAD3/SPR/VTF/ENV/PK3), Modell-Provider (MDL10) | TFM ist unnötig Windows-gebunden; Provider selbst großteils portabel |
| `Sledge.BspEditor` | `net10.0-windows` | Map-Objektmodell, Dokumente, Provider-Registry, Tools-Basis, Compile-Primitiven | viele `System.Windows.Forms`-Bezüge in UI-nahen Klassen |
| `Sledge.BspEditor.Editing` | `net10.0-windows` | Bearbeitungswerkzeuge, Dialoge, Compile-Dialog/Profile | WinForms-gebunden |
| `Sledge.BspEditor.Tools` | `net10.0-windows` | Brush-/Clip-/Entity-/Texture-/Vertex-/Prefab-Werkzeuge; Decompiler-Plugin-Schalter | WinForms/`Microsoft.Msagl.GraphViewerGDI` |
| `Sledge.BspEditor.Rendering` | `net10.0-windows` | Szenen-/Textur-/Ressourcen-Rendering, OpenGL-Shader | SharpDX/Direct3D11, `System.Drawing` |
| `Sledge.Rendering` | `net10.0-windows` | Kern-Renderer, Kamera, GPU-Ressourcen, Veldrid/SharpDX | SharpDX/D3D11, `Veldrid.ImageSharp`, `UseWindowsForms` |
| `Sledge.Shell` | `net10.0-windows` | WinForms-Shell, Dokument-/Fenster-/Hotkey-Register, Start-up/MEF | WinForms-Anwendung |
| `Sledge.QuickForms` | `net10.0-windows` | Hilfsdialoge/-steuerelemente | WinForms |
| `Sledge.Editor` | `net10.0-windows` | Anwendungs-Entrypoint, Update-Checker, Installer-Assets, cimgui | WinForms, D3D11/Vortice, `cimgui_x86/x64.dll` |
| `HammerTime.GoldSource` | `net10.0-windows` | GoldSrc-Umgebung, Game-/Mod-Verzeichnisse, WAD/FGD/Sprite-Provider, Batch-Aufbau | Kern nutzbar, aber `MessageBox`/`Process.Start`-Windows-Pfade |
| `HammerTime.Source` | `net10.0-windows` | Source-Umgebung und VMF/VTF/MDL44-Unterstützung | noch nicht portiert |
| `HammerTime.Formats.Copy` | `net10.0-windows` | JMF-Provider auf Basis von `Sledge.Formats.Map` 1.2.3 (`HammerTime.Formats`-Assemblyname) | Altbestand/Übergang |
| `HammerTime.Desktop` | `net10.0` | Avalonia-12.2.2-Host, Veldrid-Staging-Renderer, Vier-Sichten-BSP-Ansicht | baut unter Linux; Prototyp |

### 3.1 Fork-/Upstreamstand, Buildskripte und mitgelieferte Binärdateien

- **Forkstand:** Einziges Remote ist `origin
  https://github.com/hammermaps/hammertime.git`; einziger lokaler Branch ist
  `master`. Die Historie enthält den Merge `35f29312 Merge pull request #63
  from Duude92/source` und bestätigt damit den Fork von
  `Duude92/hammertime` (Sledge-Ursprung). Ein separater Upstream-Remote oder
  ein exakt berechenbarer Upstream-Diff ist im Checkout nicht konfiguriert;
  für Reproduzierbarkeit muss der Submodul-Commit `07ab695...` gepinnt und
  bei Upstream-Übernahmen ein Upstream-Remote/Compare dokumentiert werden.
- **Buildskripte:** `Build/GenerateInstall.ps1`, `BuildNewVersion.ps1`,
  `SetVersionNumber.ps1`, `SetVersionNumberConsole.ps1` sowie die
  NSIS-Skripte `Build/Sledge.Editor.Installer.nsi` und
  `Build/Sledge.Editor.New.Installer.nsi`; GitHub-Workflows unter
  `.github/workflows/`. Im Root steuert `scripts/build_hammertime.sh` das
  `dotnet publish` nach `build/hammertime/<rid>`, `scripts/stage_mod.sh` das
  Staging nach `mod/hammertime/`. Es gibt kein separates Shell-Buildskript im
  Submodul selbst.
- **Mitgelieferte Binärdateien im Quellbaum:** `Build/InsertIcons.exe`,
  `cimgui_x64.dll`, `cimgui_x86.dll`, `Sledge.Rendering/cimgui.dll` sowie
  `Resources/plugins/decompiler/{HammerTime.Decompiler.dll,
  HalfLife.UnifiedSdk.MapDecompiler.dll, Serilog.dll, Silk.NET.Maths.dll,
  WildcardMatch.dll}`. Diese sind nicht aus dem C#-Quellcode dieses
  Submoduls gebaut (bzw. Decompiler-Fremdassemblies) und müssen vor
  Redistribution auf Herkunft, Architektur, Lizenz und Virenfreiheit
  geprüft werden; mindestens `cimgui_x86.dll` entfällt mit der
  64-Bit-Only-Policy.
- **Assets:** `Resources/prefabs/*.ol` (6 Prefabs), Logos/Icons,
  `Resources/MAPFiles.pdf`; keine Karten-/WAD-/MDL-Fixtures für Tests.
- **Drittlizenzen:** Nur `LICENSE` (BSD-3-Clause) im Submodul; eine
  separate `THIRD-PARTY-NOTICES`-Datei wurde nicht gefunden. Die NuGet-
  Abhängigkeiten (u. a. Avalonia, Veldrid, SharpDX, Vortice, ImGui.NET,
  `Sledge.Formats.*`, `System.Drawing.Common`, `Veldrid.ImageSharp`) und die
  Binärdateien benötigen vor einem Release eine Attributionsliste.

Die MEF-Komposition ist zentral: `Sledge.Shell/Startup.cs:24-30` legt einen
`AggregateCatalog` an und lädt alle verwalteten Assemblies aus
`AppDomain.CurrentDomain.BaseDirectory` über
`ValidAssembliesInDirectoryContainer` (`Sledge.Common/ValidAssembliesInDirectoryContainer.cs`).
Plugins/Provider werden über `[Export(typeof(...))]` und `[Import]`/`[ImportMany]`
gefunden. Der Avalonia-Host nutzt diesen WinForms-Container derzeit noch nicht;
eine Portierung braucht eine eigene, plattformneutrale Kompositionswurzel.

## 4. Map-Objektmodell und Dokumente

### 4.1 In-Memory-Modell

`Sledge.BspEditor/Primitives/Map.cs` definiert die Wurzel:

```csharp
Map.Data : MapDataCollection          // globale Metadaten (Visgroups, Cordon, Grid, ...)
Map.Root : Root                       // Wurzelobjekt (Worldspawn + Hierarchie)
Map.NumberGenerator : UniqueNumberGenerator
```

Objekte sind `Root`, `Group`, `Solid`, `Entity` (jeweils
`Sledge.BspEditor.Primitives.MapObjects`) mit `Data`-Sammlungen für
`IMapObjectData` (u. a. `EntityData`, `VisgroupID`, `ObjectColor`,
`Texture`/`Face`-Informationen) und `MapData` (u. a. `Visgroup`, `Camera`,
`CordonBounds`, `DisplayFlags`, `Grid`). Ein `Solid` enthält Faces mit
`Sledge.BspEditor.Primitives.MapObjectData.Face` (Ebene, Textur mit
U/V-Achsen, Shift, Scale, Rotation, Face-ID). `MapDocument` bündelt `Map`,
Dateiname, Umgebung, Undo-/Änderungsverfolgung und wird von
`BspSourceDocumentLoader` aus Dateien erzeugt bzw. gespeichert.

Die IDs werden pro Map über `UniqueNumberGenerator` vergeben; sie sind
**editor-lokal und nicht als stabile Datei-IDs für ein neues Format gedacht**.
Ein neues Format braucht entweder eine explizite Persistenz-ID oder eine
Mapping-Schicht Provider ↔ Compiler.

### 4.2 Dokumentladen und Providervertrag

`IBspSourceProvider` (`Sledge.BspEditor/Providers/IBspSourceProvider.cs`)
definiert:

```csharp
IEnumerable<Type> SupportedDataTypes { get; }
IEnumerable<FileExtensionInfo> SupportedFileExtensions { get; }
bool CanSave { get; }
Task<BspFileLoadResult> Load(Stream stream, IEnvironment environment);
Task Save(Stream stream, Map map, MapDocument document = null);
```

`BspSourceDocumentLoader` (`Sledge.BspEditor/Documents/BspSourceDocumentLoader.cs`)
importiert alle Provider per MEF (`[ImportMany] Lazy<IBspSourceProvider>`),
ermittelt unterstützte Endungen für Laden/Speichern und wählt die Umgebung
(`IEnvironment`) über die Umgebungsregistry. `BspFileLoadResult` liefert `Map`,
`Messages` und `InvalidObjects`. Die aktuelle Dokumentwurzel kennt **keine**
Zellen, Chunks, Streaming-Bereiche oder formatierten Rohsektionen; ein neues
Format müsste solche Konzepte als `MapData`/`IMapObjectData` oder in einer
eigenen Dokumentklasse ergänzen.

### 4.3 Vorhandene Kartenformate

| Format | Provider | Schreiben | Belege/Besonderheiten |
| --- | --- | --- | --- |
| Quake/GoldSrc `.map` (`.max`) | `MapBspSourceProvider` (`Sledge.BspEditor/Providers/MapBspSourceProvider.cs`) | ja | Textparser, unterstützt 21-/24-Teil-Faces und Standard-U/V-Achsen; `SupportedTypes`: Solid, Entity, VisgroupID, EntityData |
| Worldcraft `.rmf`/`.rmx` | `RmfBspSourceProvider` (`:22`) | ja | nur RMF 2.2, Binärformat, Header-Prüfung `RMF`, DOCINFO optional |
| Valve `.vmf`/`.vmx` | `VmfBspSourceProvider` (`HammerTime.Source/Providers/VmfBspSourceProvider.cs`) | ja | VMF-Objektmodell (`VmfWorld`, `VmfSolid`, `VmfEntity`, `VmfSide`, `VmfEditor`) |
| J.A.C.K. `.jmf`/`.jmx` | `JmfBspSourceProvider` (`HammerTime.Formats.Copy/Providers/JmfBspSourceProvider.cs`) | ja | nutzt `Sledge.Formats.Map.Formats.JackhammerJmfFormat`; Wrapper um das alte `HammerTime.Formats`-Assembly |
| Sledge `.smf` | `NativeBspSourceProvider` (`Sledge.BspEditor/Providers/NativeBspSourceProvider.cs`) | ja | serialisiert das komplette Map-Objektmodell über `SerialisedObjectFormatter`; nützlich als verlustfreies Zwischenformat, aber kein Spielformat |
| Wavefront `.obj` | `ObjBspSourceProvider` (`Sledge.BspEditor/Providers/ObjBspSourceProvider.cs`) | ja | nur Solids, kein Entity-/Texturmodell |
| BSP (GoldSrc) | `HammerTime.Desktop/Rendering/BspGeometryLoader.cs` | nein | nur Lesezugriff für die Staging-Ansicht (Faces über Surfedges), keine Bearbeitung |

Es gibt **keinen** Provider für das geplante `bsp-next`-Format. Die
Provider-Registry erlaubt aber, ihn additiv zu ergänzen, ohne bestehende
Formate zu ändern.

## 5. Compiler-Pipeline

### 5.1 Grundbausteine

`Sledge.BspEditor/Compile/` trennt:

- `Batch` (`Batch.cs`): Variable (`MapFile`, `MapFileName`,
  `WorkingDirectory`), Steps, `Successful`-Flag.
- `BatchStep`/`BatchCallback`: Callbacks mit `BatchStepType` (u. a.
  `ExportDocument`, `RunBuildExecutable`, `CheckIfSuccessful`,
  `ProcessBuildResults`, `DeleteWorkingDirectory`, `RunGame`).
- `BatchProcess` (`BatchProcess.cs`): startet ein externes Programm mit
  Variablen-Substitution, `WorkingDirectory`, optionalem
  Output-/Error-Interception und Prozess-Exit-Await.
- `CommandProcess` (`CommandProcess.cs`): Hülle für Shell-Kommandos; auf
  Windows `cmd /c {process}`, auf Nicht-Windows leerer Dateiname mit
  `/c {process}` — **auf Linux fehlerhaft**.
- `CompileSpecification`/`CompilePreset`/`CompileTool`/`CompileParameter`
  (`Components/Compile/Specification/`): beschreiben auswählbare
  Compile-Presets und Parameter.
- `BuildProfile`/`BuildProfileRegister`: vom Editor verwaltete Profile.

### 5.2 GoldSrc-Umgebung

`HammerTime.GoldSource/Goldsource/GoldsourceEnvironment.cs` implementiert
`IEnvironment`, `IDynamicSizeGridEnvironment` und hält u. a. `BaseDirectory`,
`ModDirectory`, `GameDirectory`, `GameExe`, `ToolsDirectory`, `CsgExe`,
`BspExe`, `VisExe`, `RadExe`, `FgdFiles`, `AdditionalTextureFiles`,
`ExcludedWads`, `GameCopyBsp`, `GameRun`, `GameAsk`, `MapCopy*`,
`CordonBounds`-Optionen. Die Standardverzeichnisse werden in `Directories`
gebildet (`<mod>_addon`, `<mod>_downloads`, `<mod>_hd`, `<mod>`, ggf.
`<game>`-Varianten, Tools-/FGD-Verzeichnisse, Editor-Verzeichnis).

`CreateBatch` (ab `:330`) baut den Ablauf:

1. Export des Dokuments als `.map` in ein temporäres Arbeitsverzeichnis;
2. optionale `PreTool`-Kommandos;
3. `CSG`, `BSP`, `VIS`, `RAD` jeweils als `BatchProcess` mit dem konfigurierten
   Tool-Pfad und den `CompileSpecification`-Parametern;
4. optionale `PostTool`-Kommandos;
5. `CheckIfSuccessful`: Existenz/Inhalt der `.err`-Datei und Vorhandensein der
   `.bsp`;
6. `ProcessBuildResults`: Kopieren von BSP/MAP/RES/ERR/LOG sowie `.lin`/`.pts`
   in Map-/Game-Verzeichnisse gemäß Optionen;
7. Löschen des Arbeitsverzeichnisses;
8. optional `RunGame`: `MessageBox`-Rückfrage, `Process.Start(GameExe, flags)`
   mit `-game <mod> -dev -console +map "<name>"`.

Die Parameter (`CSG`, `BSP`, `VIS`, `RAD`, `PreTool`, `PostTool`) kommen aus
den Compile-Specifications/Profilen; die Tool-Pfade werden über
`Path.Combine(ToolsDirectory, CsgExe)` usw. gebildet. Die aktuelle Umgebung
erwartet also, dass die `px*`-CLI kompatibel bleibt. Eine Formatumschaltung
muss daher entweder über zusätzliche Compile-Parameter/Schritte oder einen
Format-spezifischen Batch-Adapter erfolgen.

### 5.3 Windows-Bindungen in der Pipeline

- `System.Windows.Forms` wird direkt in `GoldsourceEnvironment.cs` (u. a.
  `MessageBox` ab `:445`, `:459`, `:482`), `BatchProcess.cs`, `Batch.cs`
  (WinForms-Dialoge) und `BspSourceDocumentLoader.cs` verwendet.
- `CommandProcess` ist auf Nicht-Windows nicht funktionsfähig (leerer
  Dateiname); für Linux muss `sh -c` oder besser ein direkter Prozessaufruf
  ohne Shell verwendet werden.
- `Process.Start(exe, flags)` in `GoldsourceEnvironment` verlässt sich auf
  Shell-/Pfadauflösung; unter Linux müssen Pfad, Ausführbarkeit und
  Arbeitsverzeichnis explizit gesetzt werden.
- `Sledge.BspEditor.Tools/Plugins/Plugins.cs` kopiert/löscht Decompiler-Dateien
  per `cmd.exe` (`/C copy ...`, `timeout 2 & del ...`) und ist damit reines
  Windows-Verhalten.
- Update-/Installer-Pfade (`Sledge.Editor/Update/UpdateChecker.cs`,
  `UpdaterForm.cs`, NSIS-Skripte, `UpdateChecker`-Prozessstart) sind
  Windows-spezifisch.

## 6. Oberfläche und Rendering

### 6.1 Bestehender WinForms-Editor

- `Sledge.Shell` ist die WinForms-Anwendungsschale mit MEF-Komposition,
  Fenster-/Dokumentregistern, Hotkeys, Übersetzungen und Einstellungen.
  `Startup.Run` setzt `Application.EnableVisualStyles()`, WinForms-
  Exception-Handler und startet `Forms.Shell`.
- `Sledge.Editor` ist der Entrypoint (`Hammertime.Editor`); enthält Update-
  Prüfung, Installer-Bezüge und `cimgui_x86.dll`/`cimgui_x64.dll` als
  Content-Assets.
- `Sledge.Rendering` und `Sledge.BspEditor.Rendering` rendern überwiegend mit
  SharpDX/Direct3D11 (4.2.0) und Veldrid; zusätzlich werden
  `Vortice.D3DCompiler`/`Vortice.DXGI` (3.2.0) und
  `Veldrid.ImageSharp` (4.9.0) referenziert. `System.Drawing` wird für
  Texturen/Bitmaps und Farben genutzt.
- Die UI ist funktional umfangreich (Tools, Dialoge, Compile-Fenster,
  Texture-Browser, Prefabs), aber durch WinForms und D3D11 stark an Windows
  gebunden.

### 6.2 Avalonia-Prototyp `HammerTime.Desktop`

- Projekt: `net10.0`, `OutputType=WinExe`, Avalonia 12.2.2
  (`Avalonia`, `Avalonia.Desktop`, `Avalonia.Themes.Fluent`,
  `Avalonia.Diagnostics` nur Debug), `Sledge.Formats.Bsp` 1.0.15,
  Veldrid 4.9.0, Veldrid.SPIRV 1.0.15; `global.json` pinnt .NET SDK 10.0.100.
- Inhalt: `Program.cs`/`App.axaml.cs` starten den klassischen Desktop-
  Lifetime; `MainWindow.axaml` hostet den Staging-Viewport.
- `Rendering/StagingViewportRenderer.cs` erzeugt
  `GraphicsDevice.CreateD3D11(...)` auf Windows bzw.
  `GraphicsDevice.CreateVulkan(...)` auf Linux; `StagingViewportSurface`
  zeichnet ein GLSL/SPIR-V-Dreieck über einen begrenzten GPU-Readback-Ring und
  testet Resize/Dispose.
- `Rendering/BspGeometryLoader.cs` öffnet GoldSrc-BSPs, liest Faces über
  Surfedges und projiziert die triangulierte Geometrie in vier statische
  Ansichten. Drei orthografische Ansichten haben Grid, mausradzentrierten Zoom
  und Pan mit mittlerer/rechter Taste.
- Laut `HammerTime.Desktop/README.md` fehlen Texturen, Selektion/
  Bearbeitungsoperationen, navigierbare Perspektive, andere Kartenformate und
  der vollständige Dokument-Workflow. Der WinForms-Editor bleibt deshalb
  vorerst der einzige vollständige Editor.

**Bewertung:** Der Avalonia-Host ist ein belastbarer Startpunkt für einen
64-Bit-Linux/Windows-Editor, aber kein fertiger Ersatz. Für Phase 1 sollte der
neue Format-Provider zuerst in einer plattformneutralen Bibliothek entstehen
(damit er ohne WinForms getestet werden kann); die Avalonia-UI kann danach
schrittweise Dokument-/Compile-Funktionen übernehmen.

## 7. Plugins, Prefabs, Game-Data und Assets

- **MEF-Plugins:** Alle Provider/Commands/Components werden über
  `System.ComponentModel.Composition` exportiert und beim Start aus dem
  Anwendungsverzeichnis geladen. Das ist erweiterbar, aber ohne explizite
  API-Versionierung; ein neuer Format-Provider würde als weiteres Plugin
  erscheinen.
- **Decompiler-Plugin:** `Plugins.cs` schaltet `HammerTime.Decompiler.dll` per
  `cmd.exe`-Copy/Delete um (Windows-spezifisch).
- **Prefabs:** `Resources/prefabs/*.ol` (6 Dateien) werden vom Editor geladen;
  das `.ol`-Format ist Sledge-eigen und kein Spielkartenformat.
- **Game-Data/FGD:** `FgdGameDataProvider`/`FgdProvider` lesen FGD-Dateien;
  `GoldsourceEnvironment` lädt sie über `FgdFiles`. Für ein neues Format
  müssen Entity-Definitionen und Brush-Flags aus dem FGD in das neue
  Format/den neuen Compiler abgebildet werden.
- **Texturen:** Provider für WAD3 (#include), SPR, ENV, PK3, VTF/VMT; die
  Avalonia-Staging-Ansicht nutzt noch keine Texturen. Ein neues Format mit
  Material-/Texture-Referenzen braucht eine verbindliche
  Namens-/Pfadauflösung (PrimeXT ist case-insensitiv; siehe AGENTS.md).
- **Modelle:** MDL10 (GoldSrc) und MDL44 (Source) als `IModelProvider`;
  PrimeXT nutzt MDL10/PrimeXT-`studiohdr2`; die Editor-Unterstützung für
  PrimeXT-spezifische `studiohdr2`-Daten ist im HLAM-Fork konzentriert und
  nicht im Karteneditor.
- **Assets:** Logo/Icons, `Resources/MAPFiles.pdf`, Prefabs; keine
  Spiel-WADs/MDLs im Editor-Submodul.

## 8. 64-Bit- und Plattform-Audit

### 8.1 32-Bit-Befunde

| Stelle | Befund | Entfernungsschritt |
| --- | --- | --- |
| `HammerTime.sln:60-68` und Solution-Konfigurationen | `Debug|x86`, `Release|x86`, `Debug (Extra)|x86` für zahlreiche Projekte | x86-Konfigurationen aus der Solution entfernen; nur `Any CPU`/`x64` behalten. |
| `Sledge.DataStructures/Sledge.DataStructures.csproj:26-74` | Mehrere `PlatformTarget x86`-PropertyGroups | Auf `AnyCPU`/`x64` umstellen; sicherstellen, dass `PlatformTarget` nicht implizit 32-Bit erzwingt. |
| `Sledge.Editor/Sledge.Editor.csproj:191-205` | `cimgui_x86.dll` und `cimgui_x64.dll` als Content mit Link `cimgui.dll` | Nur x64-Asset behalten (oder RID-/Architekturwahl), x86-Datei löschen. |
| `.github/workflows/dotnet-build-package.yml:14-16, 43-55` | Matrix `arch: [x86, x64]`; NSIS-Installer mit `{arch}` | Auf `x64` reduzieren; Release-Schritt nur x64-Artefakt. |
| `.github/workflows/dotnet-build-development.yml:20-24` | `dotnet build -c Release -p:Platform=x86` | Auf x64/`Any CPU` unter 64-Bit-Prozess umstellen; Development-Artefakt nicht mehr x86. |
| `Sledge.Packages`/NuGet-Assets | `System.Drawing.Common` 5.0.3, SharpDX/Veldrid/ImageSharp-RIDs | x86-spezifische Native-Assets entfernen; `win-x64`/`linux-x64` prüfen. |
| Avalonia-Host | `net10.0` (AnyCPU), Veldrid wählt D3D11/Vulkan; keine x86-Pakete | Publish auf `win-x64`/`linux-x64` festlegen; kein x86-RID. |
| Build-/Release-Dokumentation | `dotnet build -p:Platform=x64` im Root-Rezept, x86 aber noch in Workflows/Projekten | Alte Doku/CI auf x64 konsolidieren; `global.json`/`Directory.Build.props` ins Submodul aufnehmen (derzeit untracked). |

### 8.2 Windows-/Linux-Parität

| Bereich | Windows | Linux | Bewertung |
| --- | --- | --- | --- |
| Avalonia-Host | Veldrid D3D11 | Veldrid Vulkan (GLFW/SDL nötig) | Build unter Linux verifiziert; Laufzeit-Start nicht getestet. |
| Kernbibliotheken | `net10.0`/`net10.0-windows` | nur die 5 `net10.0`-Projekte bauen | Für echte Parität müssen mehr Domänenprojekte auf `net10.0` umgestellt werden (`Sledge.Providers`, `Sledge.BspEditor`, `HammerTime.GoldSource`). |
| UI | WinForms-Shell vollständig | keine WinForms | Avalonia-Port muss schrittweise Dokument-/Menü-/Dialogfunktionen übernehmen. |
| Rendering | D3D11/SharpDX/Vortice + Veldrid | nur Veldrid/Vulkan im Desktop-Prototyp | Der alte Renderer ist nicht portierbar ohne neue Backend-Abstraktion; Veldrid im Desktop-Host ist der Pfad. |
| Compile | `cmd /c`, `MessageBox`, `Process.Start` | `CommandProcess` kaputt, WinForms-Dialoge fehlen | Prozessausführung und UI-Rückfragen in plattformneutrale Services kapseln. |
| Pfade | Backslash-Pfade in Teilen des Codes/Assets | `Path.Combine` überwiegend, aber `cmd`-Strings hart codiert | Pfad-/Shell-Code bereinigen, Tests auf beiden Plattformen. |
| Packaging | NSIS/Windows-Zip, `cimgui_*.dll` | `dotnet publish -r linux-x64` im Desktop-README | Gemeinsames RID-basiertes Publish-Verfahren definieren. |

## 9. Eignung für `bsp-next` und Integrationsvorschlag

### 9.1 Was direkt wiederverwendet werden kann

- `Map`/`Root`/`Solid`/`Entity`/`Face`-Modell und Undo-fähige
  Dokumentoperationen als Editor-Domänenmodell.
- `IBspSourceProvider` als Lade-/Speicher-Schnittstelle; ein neuer Provider
  kann ein `bsp-next`-Dokument in `Map` übersetzen und zurück serialisieren.
- `CompileSpecification`/`Batch`/`BatchProcess` für den Aufruf der
  `px*`-Pipeline (nach Entfernen der WinForms-/Shell-Abhängigkeiten).
- FGD-/Textur-/Prefab-Provider für Editor-Komfortfunktionen.
- Vier-Sichten-/Grid-/Kamera-Grundlagen im Avalonia-Prototyp sowie
  `BspGeometryLoader` als Referenz für BSP-Geometrie (nur lesend).
- Lizenz (BSD-3-Clause) erlaubt Wiederverwendung mit Attributshinweis.

### 9.2 Was fehlt bzw. geändert werden muss

1. **Format-Provider:** `BspNextSourceProvider` (oder gleichwertig) mit
   Validierung, Versionierung, Zell-/Chunk-Mapping und Roundtrip-Tests.
   Entscheidung nötig, ob der Editor primär das neue Format oder weiterhin
   `.map`/`.vmf` bearbeitet und `bsp-next` nur als BSP-Ziel/Import dient.
2. **Stabile IDs/Referenzen:** Editor-`NumberGenerator`-IDs sind flüchtig;
   das neue Format braucht explizite IDs oder eine deterministische
   Mapping-Strategie für Entities/Faces/Materialien.
3. **Compile-Adapter:** `px*`-CLI um Format-/Zelloptionen erweitern oder einen
   Konverter `.map`/VMF → `bsp-next` bereitstellen; Batch/Profile müssen
   Format-spezifische Schritte und Fehlerauswertung kennen.
4. **Render-Backend:** Avalonia/Veldrid-Port muss Texturen, Materialien,
   Perspektive, Picking und größere Szenen beherrschen; der WinForms-/
   SharpDX-Pfad wird nicht zum Träger des neuen Editors.
5. **Plattformneutralität:** WinForms/`MessageBox`/`cmd.exe`/D3D11 aus den
   gemeinsam genutzten Pfaden entfernen; TFM der Domänenprojekte auf
   `net10.0` senken, wo möglich.
6. **64-Bit-Policy:** x86-Konfigurationen, `cimgui_x86.dll`, CI-x86 und
   x86-Installer entfernen; Publish nur `win-x64`/`linux-x64`.
7. **Tests:** Format-Roundtrip-, Provider- und Batch-Tests ergänzen; aktuell
   existiert kein Testprojekt.
8. **Submodul-Hygiene:** Die lokalen Portierungsänderungen sind noch nicht im
   Submodul committet; vor einer reproduzierbaren Integration müssen sie in
   `utils/hammertime` committet und im Root-Submodul aktualisiert werden.

### 9.3 Empfohlene Entscheidung

- **Submodul beibehalten:** HammerTime bleibt als eigenständiges Submodul
  versioniert (wie in `AGENTS.md` beschrieben). Kein Kopieren des Codes in
  PrimeXT; stattdessen klare API-/Format-Grenzen.
- **Zielhost Avalonia:** `HammerTime.Desktop` ist der 64-Bit-Zielhost für
  Windows und Linux; WinForms bleibt Übergang für bestehende Editierfunktionen.
- **Neuer Provider + Compile-Adapter:** Formatunterstützung als eigener
  `IBspSourceProvider` plus Format-spezifischer Batch-/Tool-Adapter, nicht als
  Fork der bestehenden Provider.
- **Gemeinsame 64-Bit-Only-Policy:** Editor, Engine, Tools und CI werden
  gemeinsam auf x64 umgestellt; 32-Bit-Artefakte werden nicht mehr gebaut oder
  veröffentlicht.

## 10. Offene Fragen an die Format-/Editor-Planung

1. Soll HammerTime `bsp-next` direkt editieren (inkl. Zellen/Chunks und
   Streaming-Grenzen) oder weiterhin `.map`/`.vmf` als Autorenformat nutzen
   und nur ein neues BSP schreiben?
2. Welche Entity-/Brush-Felder und Materialreferenzen muss der Provider
   verlustfrei abbilden, und welche Editor-Komfortdaten (`Visgroup`,
   `ObjectColor`, Cordon, Kamera) bleiben reine `.smf`-Metadaten?
3. Welche stabilen IDs vergibt das Format (Entities, Faces, Brushes,
   Materialien), und wie werden sie beim Import/Export von `.map`/`.vmf`
   erhalten?
4. Welche Maps/Assets und Minimal-Fixtures stehen für automatische
   Roundtrip-Tests zur Verfügung? Im Submodul sind keine Testmaps enthalten.
5. Soll der Avalonia-Host zuerst Compile-/Dokumentfunktionen oder zuerst
   Rendering/Editing-Parität erhalten?
6. Wie werden Windows- und Linux-Pakete versioniert und ausgeliefert
   (`win-x64`/`linux-x64`, selbstenthaltend oder framework-dependent)?
7. Wie wird mit dem Windows-only-Update-/Decompiler-Code umgegangen
   (deaktivieren, durch plattformneutrale Plugins ersetzen, aus dem
   Releasepfad entfernen)?

## 11. Quellen- und Befehlsnachweis

- Build/Tests: `dotnet build HammerTime.Desktop/HammerTime.Desktop.csproj -c
  Release --no-restore`; `dotnet build HammerTime.sln -c Release -p:Platform=x64
  -p:EnableWindowsTargeting=true --no-restore` (beide Exit 0).
- Kernpfade: `HammerTime.Desktop/README.md`, `HammerTime.Desktop/*.axaml.cs`,
  `HammerTime.Desktop/Rendering/*.cs`, `Sledge.BspEditor/Providers/*.cs`,
  `Sledge.BspEditor/Documents/BspSourceDocumentLoader.cs`,
  `Sledge.BspEditor/Compile/*.cs`,
  `HammerTime.GoldSource/Goldsource/GoldsourceEnvironment.cs`,
  `Sledge.Shell/Startup.cs`, `Sledge.Common/ValidAssembliesInDirectoryContainer.cs`,
  `Sledge.BspEditor.Tools/Plugins/Plugins.cs`,
  `Sledge.Editor/Sledge.Editor.csproj`, `HammerTime.sln`,
  `.github/workflows/dotnet-build-*.yml`.
- Format-/Tool-Gegenstück: `docs/new-map-format/audit.md` und
  `plans/bsp-next.md`.
