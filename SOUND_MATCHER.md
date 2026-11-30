# RealTimeAudioLab DRUMTRONIQUE SOUND MATCHER PROFESSIONAL

RC3 interface / RC6 RESEARCH · Documentation REV3

![Professional launcher](assets/sound-matcher/launcher.jpg)

- [Sound Matcher Manual (DE, PDF)](docs/DRUMTRONIQUE_Sound_Matcher_Manual_DE.pdf)
- [Sound Matcher Manual (EN, PDF)](docs/DRUMTRONIQUE_Sound_Matcher_Manual_EN.pdf)
- [Sound Matcher guide / overview](SOUND_MATCHER.md)

## DE

DRUMTRONIQUE SOUND MATCHER PROFESSIONAL ist ein separates Windows-Werkzeug für die Entwicklung synthetischer Drum-Klänge aus WAV-Referenzen. Es ergänzt DRUMTRONIQUE V1.0.0 FINAL, ohne Samples in der Hardware abzuspielen. Die Oberfläche trägt V1.0.0 RC3; das neueste verfügbare Quellarchiv ist RC6 RESEARCH (mit unverändertem RC3-Studio und separater Dual-Square-Forschung).

### Installation

Das vollständige Matcher-Quellarchiv in einen beschreibbaren Ordner entpacken. BUILD_ALL_WINDOWS.bat startet den lokalen Build (Internet, Python x64 und MSYS2/UCRT-GCC; fehlende Komponenten können nach Zustimmung installiert werden). Das Skript erzeugt eine virtuelle Umgebung, render.dll und dist/DRUMTRONIQUE/DRUMTRONIQUE.exe. Den gesamten dist-Ordner zusammenhalten. Bei Fehlern BUILD_LOG.txt prüfen. Ein bereits funktionierendes Windows-Paket kann direkt gestartet werden; RC6 wurde hier nicht erneut unter Windows gebaut.

### Studio

Eine einzelne, möglichst sauber geschnittene, nicht übersteuerte Drum-WAV verwenden; empfohlen sind 44,1 kHz, PCM16, mono. Der Matcher normalisiert das Zahlenformat, mittelt Stereo zu Mono, resampelt auf 44,1 kHz und ergänzt 100 ms Tail plus Padding auf 256 Frames. Stille und nicht endliche Daten sind unzulässig. Keine Akkorde, kompletten Loops oder Hintergrundmusik als Einzelklang verwenden.

Open WAV → Instrument auto oder passendes Profil (z. B. cowbell) → Quality → Analyze & optimize. Quick = 2, Standard = 25, High = 150 globale Generationen pro Suchlauf; drei Läufe plus lokale Verfeinerung. High erneut starten, wenn Quick noch nicht überzeugt. PROGRESS/ETA_GLOBAL schätzt nur die globale Suche, nicht die gesamte Laufzeit. Cancel beendet den Suchprozess. Während der Suche gezeigte Nullwerte sind keine fertigen Patches.

Nach Abschluss Match 1–3 (bis zu drei unterschiedliche Kandidaten) auswählen. Play original spielt die aufbereitete Referenz, Play match rendert die aktuellen 24 Reglerwerte neu. RMS A/B spielt gespeicherte, RMS-abgeglichene Original-/Match-Paare; manuelle Änderungen wirken darauf nicht. Open plots zeigt Spectrum.png und Envelope.png. Niedriger Loss ist besser innerhalb desselben Profils, aber keine Prozentangabe oder Garantie für subjektive Ähnlichkeit.

Zuerst RTD-Kompatibilitätspatch für den Matcher anwenden und die Windows-EXE neu bauen (siehe separates Patch-Paket). Danach Use existing RTD wählen und eine Kopie des gewünschten FINAL-Kits importieren (z. B. K001.rtd). Zielkanal 1–10, freien Slot 0–127 und ASCII-Kitname (1–23 Zeichen) einstellen. Export RTD schreibt Kxxx.rtd und prüft CRC. Bestehende Ausgabedateien werden nicht überschrieben. Auf dem PC zunächst in einen separaten Ordner exportieren, SD sichern und die Datei nach /RTAL_DRUMTRONIQUE/KITS/ kopieren. Im KIT Manager laden oder CC32=0 und PC=Slot senden. Anschließend auf der Hardware abhören.

Wichtig: Ungepatchtes RC3/RC6 verwendet RTDK, FINAL erwartet RDTK. Der separate kit.py-Patch liest beide Kennungen und schreibt RDTK; vor Import/Export installieren. Die internen Factory-Vorlagen des PC-Matchers stammen noch aus der Acht-Patch-Zuordnung (8 + wiederholte letzte 2 Patches). Sie entsprechen nicht den korrigierten internen FINAL-Kits. Use existing RTD / Import RTD erhält die neun nicht bearbeiteten Klangprogramme und den Master-Wert aus der FINAL-Bibliothek. Batch verwendet dagegen die ältere TIGHT-Basis, sofern nicht per CLI eine andere interne Vorlage gewählt wird; exportierte Kits daher überprüfen und bei Bedarf im Kit Builder aus einer FINAL-Vorlage nachbauen. Batch-Kategorien und feste Hardware-Kanalnamen stimmen nicht vollständig überein.

![Studio](assets/sound-matcher/studio.jpg)

![Analysis](assets/sound-matcher/analysis.jpg)

### Kit Builder

Import RTD lädt ein vollständiges Basis-Kit. WAV weist den zehn Zeilen Referenzen zu; Edit bearbeitet alle 24 Parameter, Original und Preview dienen der Kontrolle. Quality wählen, Optimize all startet die zugewiesenen Sounds nacheinander; nicht zugewiesene Zeilen behalten ihre bisherigen Basis- oder Editwerte. Save project speichert Projektversion 2 inklusive WAV-Daten und SHA-256; Open project lädt und prüft diese. Name und Slot setzen, Export RTD erstellt ein komplettes Kit.

![Kit Builder](assets/sound-matcher/kit-builder.jpg)

### Batch Converter

Input und Output über Browse wählen (getrennte Verzeichnisse). Workers (Standard 2), Iterations (25 in der GUI), Slot (Startslot 0) einstellen. Falls die Start-/Cancel-Schaltflächen wie auf der Aufnahme nicht sichtbar sind, Fenster vergrößern oder die Kommandozeile verwenden. Start / resume batch verarbeitet WAV-Dateien rekursiv, dedupliziert Berechnungen nach Inhalt und verwendet Dateinamen-/Audioheuristiken. Identische Dateien teilen die Berechnung, können aber mehrere Zuordnungen ergeben. Fertige Jobs werden gecacht; keine Wiederaufnahme mitten in einer Optimierung. summary.json enthält Zuweisungen, Fehler und Konflikte. Stoppt bei Slotgrenze 127; vorhandene abweichende RTD-Dateien werden nicht überschrieben.

```bash
python batch.py INPUT --out OUTPUT --workers 2 --iterations 25 --slot 0
```

![Batch Converter](assets/sound-matcher/batch.jpg)

### DSP / Research

Der Renderer (render.c) verwendet dieselbe Integer-DSP-Implementierung wie die FINAL-Firmware: drum.c, drum.h und drum_tables.h sind byteidentisch. Ein Kandidat p besitzt 24 ganzzahlige Parameter (0–127). 19 Positionen werden gesucht, OSC VEL, NOISE STEREO, NOISE VEL, PAN und CHOKE bleiben im jeweiligen Suchlauf auf dem Basiswert. Der Renderer triggert Kanal 1 mit Velocity 127, erzeugt Stereo-Q15, mittelt auf Mono und verwendet deterministische RNG-Seeds. Keine Echtzeit-FFT auf dem ESP32.

Der adaptive Basisfehler L_ad enthält normiertes FFT-Spektrum, RMS-Hüllkurve, STFT-Distanzen (256/512/1024), logarithmischen RMS-Amplitudenfehler und Attack (erste 30 ms). Die Profilgewichte unterscheiden sich nach Instrument. L_psy ergänzt Mel- und logarithmische STFT-Merkmale, dominante Frequenztrajektorie, Spektralform, Attack und einen A-bewerteten Energieproxy (kein validiertes Hörmodell, keine LUFS-Messung).

Für Cowbell: bis zu acht Zielpeaks von 150–10.000 Hz; Mindestprominenz 3,5 % des Maximums, Abstand etwa 65 Hz. Peakbänder ±45 Hz, zeitabhängige Energie über 1024er Fenster mit Hop 256, Gauß-Bänder σ=65 Hz. Der Resonanzfehler bewertet relative Peaks (40 %), zeitlichen Verlauf (25 %), überschüssige Energie außerhalb der Bänder (15 %) und Spektralform (20 %).

Differential Evolution (SciPy), Seeds 42/43/44, Populationsfaktor 7; kontinuierliche Suchwerte werden gerundet und auf 0–127 begrenzt. Kandidaten aus internen Factory-Patches und bei identischer gebündelter Cowbell.wav historische Ergebnisse dienen als Startpunkte. Gruppenweise Koordinatenverfeinerung in Schritten 4, 2, 1; robuste Rangfolge aus dem Mittel der Seeds 0, 1 und 2. Die drei besten unterschiedlichen Patches werden gerendert (Seed 0). Die diskrete Suche garantiert kein globales Optimum.

RTD FINAL: RDTK, Version 1, 16 Byte Header, 272 Byte Payload (24 Byte Name, 10 × 24 Byte Parameter, 1 Byte Master, 7 reservierte Bytes), insgesamt 288 Byte; little-endian, CRC32 über die Payload. Der gepatchte kit.py validiert Header, Länge, Prüfsumme und 7-Bit-Werte; unverändert wäre die Kennung RTDK inkompatibel. Die native Vorschau ist kein analoger DAC-Messwert. Keine Live-Übertragung per SysEx; Dateiaustausch über SD.

RC6 RESEARCH enthält eine eigenständige C-Implementierung der in RC5 untersuchten Dual-Square-Klangfamilie B0_ORIGINAL. Zwei weich begrenzte Rechteckoszillatoren tanh(5·sin φ), gewichtete Mischung, Einpol-Tiefpass und exponentieller Abfall bilden den Klang. Der Anwender bevorzugte B0_ORIGINAL in den bisherigen Hörvergleichen. Dieser Forschungsrenderer ist NICHT im Studio-Optimierer, im RTD-Format oder in der ESP32-FINAL-Firmware integriert.

Für REV3 wurden die fünf vorhandenen RC3-Host-Regressionstests und research_rc6/validate.py unter Linux erneut erfolgreich ausgeführt. Der C/Python-Vergleich für B0 bei 44,1 kHz und 7.046 Samples ergibt 92,75 dB SNR, max. Absolutfehler 1,34 × 10⁻⁵ und Korrelation 0,999999999877 (mit gemeinsamem Vergleichsgain). Das belegt numerische Übereinstimmung mit dem Modell, nicht die Ähnlichkeit zur akustischen Referenz. Der separate RTD-Patch bestand zusätzlich Import/Export-Roundtrips mit allen 128 FINAL-Kits sowie fünf Regressionstests. Kein neuer Windows-Build, keine vollständige High-Suche und kein ESP32-Dual-Square-Test.

Der vorhandene Ein-Oszillator-DSP kann zwei unabhängige stabile Teiltöne nicht allgemein exakt reproduzieren. Die Dual-Square-Forschung adressiert diese Grenze, ist aber kein exportierbarer FINAL-Patch. Match-Ergebnisse werden daher anhand von Original, synthetischem Klang, Hüllkurve und Spektrum beurteilt. Keine Garantie auf exakte Rekonstruktion, keine Kopie des Referenzsamples im Gerät.

RealTimeAudioLab · https://github.com/RealTimeAudioLab
Unser besonderer Dank gilt Federico Ciapi (fc79) für die ursprüngliche GPL-Drum-Synthese: https://github.com/fc79/drumtonic. Lizenz- und Urheberhinweise des Original-DSP bleiben erhalten.

## EN

DRUMTRONIQUE SOUND MATCHER PROFESSIONAL is a separate Windows sound-design tool for approximating reference WAVs with synthesized drum patches. It complements DRUMTRONIQUE V1.0.0 FINAL without playing samples on the hardware. The interface identifies itself as V1.0.0 RC3; the latest available source archive is RC6 RESEARCH (unchanged RC3 Studio plus separate Dual Square research).

### Installation

Extract the entire Matcher source archive into a writable folder. BUILD_ALL_WINDOWS.bat starts the local build (internet, x64 Python and MSYS2/UCRT GCC; missing components may be installed after approval). The script creates a virtual environment, render.dll and dist/DRUMTRONIQUE/DRUMTRONIQUE.exe. Keep the entire dist folder together. Check BUILD_LOG.txt if the build fails. An existing working Windows package can be launched directly; RC6 has not been rebuilt on Windows for this revision.

### Studio

Use a single cleanly trimmed, unclipped drum WAV; 44.1 kHz mono PCM16 is recommended. The matcher normalizes the numeric representation, averages stereo to mono, resamples to 44.1 kHz and adds a 100 ms tail plus padding to 256-frame alignment. Silence and non-finite samples are invalid. Avoid chords, full loops or background music as single-sound references.

Open WAV → Instrument auto or an appropriate profile (e.g. cowbell) → Quality → Analyze & optimize. Quick = 2, Standard = 25, High = 150 global generations per search run; three runs plus local refinement. Rerun with High if Quick is not convincing. PROGRESS/ETA_GLOBAL estimates only the global search, not total duration. Cancel stops the search process. Zero values shown while optimizing are not finished patches.

After completion, select Match 1–3 (up to three distinct candidates). Play original plays the prepared reference; Play match rerenders the current 24 controls. RMS A/B plays stored RMS-matched original/match pairs; manual edits do not affect those files. Open plots displays Spectrum.png and Envelope.png. Lower loss is better within the same profile, not a percentage or a guarantee of subjective similarity.

First apply the separate Matcher RTD compatibility patch and rebuild the Windows executable. Then select Use existing RTD and import a copy of the desired FINAL kit (e.g. K001.rtd). Set target channel 1–10, unused slot 0–127 and ASCII kit name (1–23 characters). Export RTD writes Kxxx.rtd and checks CRC. Existing output files are not overwritten. Export to a separate PC folder first, back up the SD card and copy the file to /RTAL_DRUMTRONIQUE/KITS/. Load via KIT Manager or send CC32=0 and PC=slot. Audition on the hardware.

Important: unpatched RC3/RC6 uses RTDK; FINAL expects RDTK. The separate kit.py patch reads both markers and writes RDTK; install it before import/export. The PC matcher’s built-in factory templates still use the older eight-patch mapping (8 plus a repeat of the final 2 patches). They do not match the aligned internal FINAL kits. Use existing RTD / Import RTD preserves the nine untouched patches and the master value from the FINAL library. Batch uses the older TIGHT base unless another internal template is selected via CLI; check exported kits and reconstruct from a FINAL template in Kit Builder if needed. Batch categories do not fully match the fixed hardware channel labels.

![Studio](assets/sound-matcher/studio.jpg)

![Analysis](assets/sound-matcher/analysis.jpg)

### Kit Builder

Import RTD loads a full base kit. WAV assigns references to the ten rows; Edit changes all 24 parameters, Original and Preview audition the result. Select Quality and Optimize all to process assigned sounds sequentially; unassigned rows retain their existing base or edited values. Save project stores version 2 projects with embedded WAV data and SHA-256; Open project restores and checks them. Set name and slot, then Export RTD to create a complete kit.

![Kit Builder](assets/sound-matcher/kit-builder.jpg)

### Batch Converter

Choose separate Input and Output directories via Browse. Set Workers (default 2), Iterations (25 in the GUI) and Slot (starting slot 0). If the Start/Cancel buttons are not visible as in the screenshot, enlarge the window or use the command line. Start / resume batch scans WAV files recursively, deduplicates computation by content and uses filename/audio heuristics. Identical files share computation but can produce multiple assignments. Completed jobs are cached; there is no mid-optimization checkpoint. summary.json contains assignments, errors and conflicts. Export stops at slot 127; existing different RTD files are never overwritten.

```bash
python batch.py INPUT --out OUTPUT --workers 2 --iterations 25 --slot 0
```

![Batch Converter](assets/sound-matcher/batch.jpg)

### DSP / Research

The renderer (render.c) uses the same integer DSP implementation as FINAL firmware: drum.c, drum.h and drum_tables.h are byte-identical. Candidate p has 24 integer parameters (0–127). The search varies 19 positions; OSC VEL, NOISE STEREO, NOISE VEL, PAN and CHOKE stay at the base values within each search. The renderer triggers channel 1 at velocity 127, produces stereo Q15, averages to mono and uses deterministic RNG seeds. No real-time FFT on the ESP32.

The adaptive baseline loss L_ad contains normalized FFT spectrum, RMS envelope, STFT distances (256/512/1024), logarithmic RMS amplitude error and attack (first 30 ms). Profile weights depend on instrument. L_psy adds Mel and log-STFT features, dominant-frequency trajectory, spectral shape, attack and an A-weighted energy proxy (not a validated listening model or LUFS measurement).

For cowbell, up to eight target peaks from 150–10,000 Hz are detected with 3.5% minimum prominence and approximately 65 Hz spacing. Peak bands are ±45 Hz; temporal energy uses 1024-point windows with hop 256 and Gaussian bands of σ=65 Hz. Resonance loss scores relative peaks (40%), temporal evolution (25%), excess energy outside the bands (15%), and spectral shape (20%).

SciPy differential evolution uses seeds 42/43/44 and population factor 7; continuous search values are rounded and clamped to 0–127. Internal factory patches and, for a byte-identical bundled Cowbell.wav, historical results provide starting candidates. Grouped coordinate refinement uses steps 4, 2, 1; robust ranking averages seeds 0, 1 and 2. The three best distinct patches are rendered with seed 0. This discrete search does not guarantee a global optimum.

RTD FINAL: RDTK, version 1, 16-byte header, 272-byte payload (24-byte name, 10 × 24-byte parameters, 1-byte master, 7 reserved bytes), 288 bytes total; little-endian, CRC32 over the payload. Patched kit.py validates header, length, checksum and 7-bit values; unpatched RTDK is incompatible. Native preview is not an analog DAC measurement. No live SysEx transfer; exchange files via SD.

RC6 RESEARCH contains a separate C implementation of the B0_ORIGINAL Dual Square sound family investigated in RC5. Two soft-clipped square oscillators tanh(5·sin φ), a weighted mix, one-pole low-pass and exponential decay form the sound. The user preferred B0_ORIGINAL in earlier listening comparisons. This research renderer is NOT integrated into the Studio optimizer, RTD format or ESP32 FINAL firmware.

For REV3, the five existing RC3 host regression tests and research_rc6/validate.py were successfully rerun on Linux. The B0 C/Python comparison at 44.1 kHz and 7,046 samples yields 92.75 dB SNR, maximum absolute error 1.34 × 10⁻⁵ and correlation 0.999999999877 (with a shared comparison gain). This demonstrates numerical agreement with the model, not similarity to the acoustic reference. The separate RTD patch also passed import/export roundtrips with all 128 FINAL kits and five regression tests. No new Windows build, complete High search or ESP32 Dual Square test was performed.

The existing single-oscillator DSP cannot generally reproduce two independent stable partials exactly. Dual Square research addresses this limit, but is not an exportable FINAL patch. Evaluate results using the reference, synthesized sound, envelope and spectrum. Exact reconstruction is not guaranteed; the instrument does not store a copy of the reference sample.

RealTimeAudioLab · https://github.com/RealTimeAudioLab
Our sincere thanks to Federico Ciapi (fc79) for the original GPL drum synthesis: https://github.com/fc79/drumtonic. Original DSP licensing and copyright notices remain intact.

## RTD compatibility patch / RTD-Kompatibilitätspatch

See the separate archive `DRUMTRONIQUE_Sound_Matcher_RTD_Compatibility.zip`. Apply `kit.py` to the RC3/RC6 source folder, then rebuild with BUILD_ALL_WINDOWS.bat. Windows and target loading still require testing.

## Source archives

```text
DRUMTRONIQUE_SOUND_MATCHER_V1_0_0_RC3.zip
SHA-256: 68c748b5e4bc3cd84ae9c4de6a0b508706b4030c2c8e903b6f7ef0ccbd1e9520
DRUMTRONIQUE_SOUND_MATCHER_V1_0_0_RC6_RESEARCH.zip
SHA-256: 0e9f27e6bebb1dc5c69b3c89f2659d833067e3d3da10618d6d392b987654388e
```

[Download RTD compatibility patch](tools/DRUMTRONIQUE_Sound_Matcher_RTD_Compatibility.zip)
