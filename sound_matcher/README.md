# DRUMTRONIQUE SOUND MATCHER PROFESSIONAL – REV5

[Download Windows RC7 FIX1 ZIP](https://github.com/RealTimeAudioLab/RTAL-EAI-018-Drumtronique-DrumMachine/releases/download/sound-matcher-v1.0.0-rc7-fix1/DRUMTRONIQUE_Sound_Matcher.ZIP) · [Release information](https://github.com/RealTimeAudioLab/RTAL-EAI-018-Drumtronique-DrumMachine/releases/tag/sound-matcher-v1.0.0-rc7-fix1)

Download the complete RC7 FIX1 Windows ZIP from GitHub Releases, extract everything, and launch DRUMTRONIQUE.exe next to _internal. Do not copy the EXE alone. A separate Python installation should not be needed. Clean-PC validation and exact corresponding RC7 FIX1 source/build scripts remain outstanding.

Vollständiges RC7 FIX1 Windows-ZIP unter GitHub Releases herunterladen, komplett entpacken und DRUMTRONIQUE.exe neben _internal starten. EXE nicht einzeln kopieren. Separate Python-Installation sollte nicht nötig sein. Clean-PC-Test und exakt passender RC7 FIX1 Quellcode mit Build-Skripten stehen noch aus.

RC7 FIX1 writes RDTK according to the binary audit; the older patch is not required for this version. Clean-PC and target roundtrip tests remain open. Use existing RTD / Import RTD with a copy of a FINAL kit to preserve other channels and master. Verify batch assignments and internal templates.

RC7 FIX1 schreibt laut Binäraudit RDTK; der frühere Patch ist für diese Version nicht erforderlich. Clean-PC- und Hardware-Roundtrip-Test offen. Use existing RTD / Import RTD mit einer Kopie eines FINAL-Kits nutzen, um übrige Kanäle und Master zu erhalten. Batch-Zuordnungen und interne Vorlagen kontrollieren.

RC6 RESEARCH implemented B0_ORIGINAL as a standalone native C renderer: two soft-clipped square oscillators, weighted mix, one-pole low-pass and exponential decay. Prior binary audit indicates RC7 FIX1 integrates Dual Square optimization and JSON saving in Studio. No FINAL RTD export or ESP32 Dual Square synthesis.

RC6 RESEARCH implementierte B0_ORIGINAL als eigenständigen nativen C-Renderer: zwei weich begrenzte Rechteckoszillatoren, gewichtete Mischung, Tiefpass erster Ordnung und exponentieller Decay. Laut Binäraudit integriert RC7 FIX1 Dual-Square-Optimierung und JSON-Speicherung im Studio. Kein FINAL-RTD-Export, keine Dual-Square-Synthese im ESP32.

## Historical RC3/RC6 source-based reference / Historische Algorithmen

### Source-based technical overview
RC3 (historical) interface / RC6 RESEARCH · Documentation REV5

![Professional launcher](../assets/sound-matcher/launcher.jpg)

- [Sound Matcher Manual (DE, PDF)](DRUMTRONIQUE_Sound_Matcher_Manual_DE.pdf)
- [Sound Matcher Manual (EN, PDF)](DRUMTRONIQUE_Sound_Matcher_Manual_EN.pdf)

## DE

DRUMTRONIQUE SOUND MATCHER PROFESSIONAL ist ein separates Windows-Werkzeug zur Synthese von Drum-Patches aus WAV-Referenzen. Veröffentlichter Stand RC7 FIX1 (Launcher/Studio laut Binäraudit); Kit Builder und Batch zeigen noch RC3. Bilder zeigen RC3. Vollständiges Windows-ZIP unter GitHub Releases laden.

### Installation

Vollständiges RC7 FIX1 Windows-ZIP unter GitHub Releases herunterladen, komplett entpacken und DRUMTRONIQUE.exe neben _internal starten. EXE nicht einzeln kopieren. Separate Python-Installation sollte nicht nötig sein. Clean-PC-Test und exakt passender RC7 FIX1 Quellcode mit Build-Skripten stehen noch aus.

### Studio

Eine einzelne, möglichst sauber geschnittene, nicht übersteuerte Drum-WAV verwenden; empfohlen sind 44,1 kHz, PCM16, mono. Der Matcher normalisiert das Zahlenformat, mittelt Stereo zu Mono, resampelt auf 44,1 kHz und ergänzt 100 ms Tail plus Padding auf 256 Frames. Stille und nicht endliche Daten sind unzulässig. Keine Akkorde, kompletten Loops oder Hintergrundmusik als Einzelklang verwenden.

Open WAV → Instrument auto oder passendes Profil (z. B. cowbell) → Quality → Analyze & optimize. Quick = 2, Standard = 25, High = 150 globale Generationen pro Suchlauf; drei Läufe plus lokale Verfeinerung. High erneut starten, wenn Quick noch nicht überzeugt. PROGRESS/ETA_GLOBAL schätzt nur die globale Suche, nicht die gesamte Laufzeit. Cancel beendet den Suchprozess. Während der Suche gezeigte Nullwerte sind keine fertigen Patches.

Nach Abschluss Match 1–3 (bis zu drei unterschiedliche Kandidaten) auswählen. Play original spielt die aufbereitete Referenz, Play match rendert die aktuellen 24 Reglerwerte neu. RMS A/B spielt gespeicherte, RMS-abgeglichene Original-/Match-Paare; manuelle Änderungen wirken darauf nicht. Open plots zeigt Spectrum.png und Envelope.png. Niedriger Loss ist besser innerhalb desselben Profils, aber keine Prozentangabe oder Garantie für subjektive Ähnlichkeit.

Use existing RTD wählen und Kopie eines FINAL-Kits importieren. Kanal 1–10, Slot 0–127, ASCII-Name (1–23 Zeichen). In separaten PC-Ordner exportieren, SD sichern, Datei nach /RTAL_DRUMTRONIQUE/KITS/ kopieren, per KIT Manager oder CC32=0 und PC=Slot laden. Alle Factory-Slots belegt: nur nach Sicherung überschreiben.

RC7 FIX1 schreibt laut Binäraudit RDTK; der frühere Patch ist für diese Version nicht erforderlich. Clean-PC- und Hardware-Roundtrip-Test offen. Use existing RTD / Import RTD mit einer Kopie eines FINAL-Kits nutzen, um übrige Kanäle und Master zu erhalten. Batch-Zuordnungen und interne Vorlagen kontrollieren.

![Studio](../assets/sound-matcher/studio.jpg)

![Analysis](../assets/sound-matcher/analysis.jpg)

### Kit Builder

Import RTD lädt ein vollständiges Basis-Kit. WAV weist den zehn Zeilen Referenzen zu; Edit bearbeitet alle 24 Parameter, Original und Preview dienen der Kontrolle. Quality wählen, Optimize all startet die zugewiesenen Sounds nacheinander; nicht zugewiesene Zeilen behalten ihre bisherigen Basis- oder Editwerte. Save project speichert Projektversion 2 inklusive WAV-Daten und SHA-256; Open project lädt und prüft diese. Name und Slot setzen, Export RTD erstellt ein komplettes Kit.

![Kit Builder](../assets/sound-matcher/kit-builder.jpg)

### Batch Converter

Input und Output über Browse wählen (getrennte Verzeichnisse). Workers (Standard 2), Iterations (25 in der GUI), Slot (Startslot 0) einstellen. Falls die Start-/Cancel-Schaltflächen wie auf der Aufnahme nicht sichtbar sind, Fenster vergrößern oder die Kommandozeile verwenden. Start / resume batch verarbeitet WAV-Dateien rekursiv, dedupliziert Berechnungen nach Inhalt und verwendet Dateinamen-/Audioheuristiken. Identische Dateien teilen die Berechnung, können aber mehrere Zuordnungen ergeben. Fertige Jobs werden gecacht; keine Wiederaufnahme mitten in einer Optimierung. summary.json enthält Zuweisungen, Fehler und Konflikte. Stoppt bei Slotgrenze 127; vorhandene abweichende RTD-Dateien werden nicht überschrieben.

```bash
python batch.py INPUT --out OUTPUT --workers 2 --iterations 25 --slot 0
```

![Batch Converter](../assets/sound-matcher/batch.jpg)

### DSP / Research

Der Renderer (render.c) verwendet dieselbe Integer-DSP-Implementierung wie die FINAL-Firmware: drum.c, drum.h und drum_tables.h sind byteidentisch. Ein Kandidat p besitzt 24 ganzzahlige Parameter (0–127). 19 Positionen werden gesucht, OSC VEL, NOISE STEREO, NOISE VEL, PAN und CHOKE bleiben im jeweiligen Suchlauf auf dem Basiswert. Der Renderer triggert Kanal 1 mit Velocity 127, erzeugt Stereo-Q15, mittelt auf Mono und verwendet deterministische RNG-Seeds. Keine Echtzeit-FFT auf dem ESP32.

Der adaptive Basisfehler L_ad enthält normiertes FFT-Spektrum, RMS-Hüllkurve, STFT-Distanzen (256/512/1024), logarithmischen RMS-Amplitudenfehler und Attack (erste 30 ms). Die Profilgewichte unterscheiden sich nach Instrument. L_psy ergänzt Mel- und logarithmische STFT-Merkmale, dominante Frequenztrajektorie, Spektralform, Attack und einen A-bewerteten Energieproxy (kein validiertes Hörmodell, keine LUFS-Messung).

Für Cowbell: bis zu acht Zielpeaks von 150–10.000 Hz; Mindestprominenz 3,5 % des Maximums, Abstand etwa 65 Hz. Peakbänder ±45 Hz, zeitabhängige Energie über 1024er Fenster mit Hop 256, Gauß-Bänder σ=65 Hz. Der Resonanzfehler bewertet relative Peaks (40 %), zeitlichen Verlauf (25 %), überschüssige Energie außerhalb der Bänder (15 %) und Spektralform (20 %).

Differential Evolution (SciPy), Seeds 42/43/44, Populationsfaktor 7; kontinuierliche Suchwerte werden gerundet und auf 0–127 begrenzt. Kandidaten aus internen Factory-Patches und bei identischer gebündelter Cowbell.wav historische Ergebnisse dienen als Startpunkte. Gruppenweise Koordinatenverfeinerung in Schritten 4, 2, 1; robuste Rangfolge aus dem Mittel der Seeds 0, 1 und 2. Die drei besten unterschiedlichen Patches werden gerendert (Seed 0). Die diskrete Suche garantiert kein globales Optimum.

RTD: RDTK, Version 1, 16 Byte Header, 272 Byte Payload (24 Name, 240 Klangwerte, 1 Master, 7 reserviert), 288 Byte gesamt; Little Endian, CRC32 über Payload. V1.0.1 prüft alle Klangwerte und Master auf 0–127. RC7 FIX1 schreibt laut Binäraudit RDTK. Austausch über SD, kein SysEx.

RC6 RESEARCH implementierte B0_ORIGINAL als eigenständigen nativen C-Renderer: zwei weich begrenzte Rechteckoszillatoren, gewichtete Mischung, Tiefpass erster Ordnung und exponentieller Decay. Laut Binäraudit integriert RC7 FIX1 Dual-Square-Optimierung und JSON-Speicherung im Studio. Kein FINAL-RTD-Export, keine Dual-Square-Synthese im ESP32.

Für REV3 wurden die fünf vorhandenen RC3-Host-Regressionstests und research_rc6/validate.py unter Linux erneut erfolgreich ausgeführt. Der C/Python-Vergleich für B0 bei 44,1 kHz und 7.046 Samples ergibt 92,75 dB SNR, max. Absolutfehler 1,34 × 10⁻⁵ und Korrelation 0,999999999877 (mit gemeinsamem Vergleichsgain). Das belegt numerische Übereinstimmung mit dem Modell, nicht die Ähnlichkeit zur akustischen Referenz. Der separate RTD-Patch bestand zusätzlich Import/Export-Roundtrips mit allen 128 FINAL-Kits sowie fünf Regressionstests. Kein neuer Windows-Build, keine vollständige High-Suche und kein ESP32-Dual-Square-Test.

Der vorhandene Ein-Oszillator-DSP kann zwei unabhängige stabile Teiltöne nicht allgemein exakt reproduzieren. Die Dual-Square-Forschung adressiert diese Grenze, ist aber kein exportierbarer FINAL-Patch. Match-Ergebnisse werden daher anhand von Original, synthetischem Klang, Hüllkurve und Spektrum beurteilt. Keine Garantie auf exakte Rekonstruktion, keine Kopie des Referenzsamples im Gerät.

RealTimeAudioLab · https://github.com/RealTimeAudioLab
Unser besonderer Dank gilt Federico Ciapi (fc79) für die ursprüngliche GPL-Drum-Synthese: https://github.com/fc79/drumtonic. Lizenz- und Urheberhinweise des Original-DSP bleiben erhalten.

## EN

DRUMTRONIQUE SOUND MATCHER PROFESSIONAL is a separate Windows tool for synthesizing drum patches from WAV references. Published RC7 FIX1 (launcher/studio, prior binary audit); Kit Builder and Batch still show RC3. Screenshots are historical RC3. Download the complete Windows ZIP from GitHub Releases.

### Installation

Download the complete RC7 FIX1 Windows ZIP from GitHub Releases, extract everything, and launch DRUMTRONIQUE.exe next to _internal. Do not copy the EXE alone. A separate Python installation should not be needed. Clean-PC validation and exact corresponding RC7 FIX1 source/build scripts remain outstanding.

### Studio

Use a single cleanly trimmed, unclipped drum WAV; 44.1 kHz mono PCM16 is recommended. The matcher normalizes the numeric representation, averages stereo to mono, resamples to 44.1 kHz and adds a 100 ms tail plus padding to 256-frame alignment. Silence and non-finite samples are invalid. Avoid chords, full loops or background music as single-sound references.

Open WAV → Instrument auto or an appropriate profile (e.g. cowbell) → Quality → Analyze & optimize. Quick = 2, Standard = 25, High = 150 global generations per search run; three runs plus local refinement. Rerun with High if Quick is not convincing. PROGRESS/ETA_GLOBAL estimates only the global search, not total duration. Cancel stops the search process. Zero values shown while optimizing are not finished patches.

After completion, select Match 1–3 (up to three distinct candidates). Play original plays the prepared reference; Play match rerenders the current 24 controls. RMS A/B plays stored RMS-matched original/match pairs; manual edits do not affect those files. Open plots displays Spectrum.png and Envelope.png. Lower loss is better within the same profile, not a percentage or a guarantee of subjective similarity.

Select Use existing RTD and import a copy of a FINAL kit. Set channel 1–10, slot 0–127, ASCII name (1–23 characters). Export to a separate PC folder, back up SD, copy to /RTAL_DRUMTRONIQUE/KITS/, load via KIT Manager or CC32=0 and PC=slot. All factory slots are occupied: overwrite only after backup.

RC7 FIX1 writes RDTK according to the binary audit; the older patch is not required for this version. Clean-PC and target roundtrip tests remain open. Use existing RTD / Import RTD with a copy of a FINAL kit to preserve other channels and master. Verify batch assignments and internal templates.

![Studio](../assets/sound-matcher/studio.jpg)

![Analysis](../assets/sound-matcher/analysis.jpg)

### Kit Builder

Import RTD loads a full base kit. WAV assigns references to the ten rows; Edit changes all 24 parameters, Original and Preview audition the result. Select Quality and Optimize all to process assigned sounds sequentially; unassigned rows retain their existing base or edited values. Save project stores version 2 projects with embedded WAV data and SHA-256; Open project restores and checks them. Set name and slot, then Export RTD to create a complete kit.

![Kit Builder](../assets/sound-matcher/kit-builder.jpg)

### Batch Converter

Choose separate Input and Output directories via Browse. Set Workers (default 2), Iterations (25 in the GUI) and Slot (starting slot 0). If the Start/Cancel buttons are not visible as in the screenshot, enlarge the window or use the command line. Start / resume batch scans WAV files recursively, deduplicates computation by content and uses filename/audio heuristics. Identical files share computation but can produce multiple assignments. Completed jobs are cached; there is no mid-optimization checkpoint. summary.json contains assignments, errors and conflicts. Export stops at slot 127; existing different RTD files are never overwritten.

```bash
python batch.py INPUT --out OUTPUT --workers 2 --iterations 25 --slot 0
```

![Batch Converter](../assets/sound-matcher/batch.jpg)

### DSP / Research

The renderer (render.c) uses the same integer DSP implementation as FINAL firmware: drum.c, drum.h and drum_tables.h are byte-identical. Candidate p has 24 integer parameters (0–127). The search varies 19 positions; OSC VEL, NOISE STEREO, NOISE VEL, PAN and CHOKE stay at the base values within each search. The renderer triggers channel 1 at velocity 127, produces stereo Q15, averages to mono and uses deterministic RNG seeds. No real-time FFT on the ESP32.

The adaptive baseline loss L_ad contains normalized FFT spectrum, RMS envelope, STFT distances (256/512/1024), logarithmic RMS amplitude error and attack (first 30 ms). Profile weights depend on instrument. L_psy adds Mel and log-STFT features, dominant-frequency trajectory, spectral shape, attack and an A-weighted energy proxy (not a validated listening model or LUFS measurement).

For cowbell, up to eight target peaks from 150–10,000 Hz are detected with 3.5% minimum prominence and approximately 65 Hz spacing. Peak bands are ±45 Hz; temporal energy uses 1024-point windows with hop 256 and Gaussian bands of σ=65 Hz. Resonance loss scores relative peaks (40%), temporal evolution (25%), excess energy outside the bands (15%), and spectral shape (20%).

SciPy differential evolution uses seeds 42/43/44 and population factor 7; continuous search values are rounded and clamped to 0–127. Internal factory patches and, for a byte-identical bundled Cowbell.wav, historical results provide starting candidates. Grouped coordinate refinement uses steps 4, 2, 1; robust ranking averages seeds 0, 1 and 2. The three best distinct patches are rendered with seed 0. This discrete search does not guarantee a global optimum.

RTD: RDTK, version 1, 16-byte header, 272-byte payload (24 name, 240 sound values, 1 master, 7 reserved), 288 bytes total; little endian, payload CRC32. V1.0.1 validates every sound and master value (0–127). RC7 FIX1 writes RDTK per binary audit. Exchange via SD, no SysEx.

RC6 RESEARCH implemented B0_ORIGINAL as a standalone native C renderer: two soft-clipped square oscillators, weighted mix, one-pole low-pass and exponential decay. Prior binary audit indicates RC7 FIX1 integrates Dual Square optimization and JSON saving in Studio. No FINAL RTD export or ESP32 Dual Square synthesis.

For REV3, the five existing RC3 host regression tests and research_rc6/validate.py were successfully rerun on Linux. The B0 C/Python comparison at 44.1 kHz and 7,046 samples yields 92.75 dB SNR, maximum absolute error 1.34 × 10⁻⁵ and correlation 0.999999999877 (with a shared comparison gain). This demonstrates numerical agreement with the model, not similarity to the acoustic reference. The separate RTD patch also passed import/export roundtrips with all 128 FINAL kits and five regression tests. No new Windows build, complete High search or ESP32 Dual Square test was performed.

The existing single-oscillator DSP cannot generally reproduce two independent stable partials exactly. Dual Square research addresses this limit, but is not an exportable FINAL patch. Evaluate results using the reference, synthesized sound, envelope and spectrum. Exact reconstruction is not guaranteed; the instrument does not store a copy of the reference sample.

RealTimeAudioLab · https://github.com/RealTimeAudioLab
Our sincere thanks to Federico Ciapi (fc79) for the original GPL drum synthesis: https://github.com/fc79/drumtonic. Original DSP licensing and copyright notices remain intact.


**Scope:** RC7 FIX1 features based on the V1.0.0 repository binary audit. Exact corresponding source and clean-PC execution not verified in REV5. Earlier RC3/RC6 measurements are historical.

**Corresponding source:** The exact RC7 FIX1 Python/C sources and build scripts must accompany binary distribution in accordance with applicable GPL obligations. They are not provided in this snapshot; a release link alone does not establish compliance.
