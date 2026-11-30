# DRUMTRONIQUE — Bedienung / User guide

![DRUMTRONIQUE · enclosure visualization](assets/gui/device-front.jpg)

Überarbeitete GUI-Visualisierungen / Retouched interface illustrations.

**V1.0.0 FINAL**

## Deutsch

**MAIN und Kits:** Drum auswählen, OSC/NOISE/MIX bearbeiten. Parametertitel 1,5 Sekunden halten für Hilfe. MIDI CC14 wählt die Drum ebenfalls. KIT Manager: K000–K127 mit Namensvorschau, LOAD, RENAME, SAVE, SAVE AS. Bestätigungsaufforderungen beachten; Änderungen vor LOAD sichern.

Die drei internen Kits CLASSIC, TIGHT und INDUSTR entsprechen K000–K002 der Factory Library (je zehn Patches, Master 127). Ohne SD-Karte oder bei fehlenden Dateien können diese Slots im KIT Manager oder per MIDI Program Change (Bank 0) geladen werden. Gültige SD-Dateien und Backups haben Vorrang; vorhandene ungültige Dateien bleiben Ladefehler. Ohne SD ist Speichern nicht möglich; Songs benötigen ihre SD-Referenzen.

**SEQ:** PLAY startet in INT auf Step 1, STOP beendet neue Trigger, Ausklänge bleiben. BPM antippen öffnet SEQ SETUP: INT/EXT, Tempo 40–300 BPM, Swing 0–45%, Länge 16/32/64. EXT zeigt geglättete BPM oder WAIT. Clock-Wechsel stoppt Transport. Drum-Taste kurz antippen zur Auswahl, lang zum Anspielen. Farbige Steps sind aktiv; kurzer Tap toggelt (außer REC STEP), langer Tap selektiert. Weißer Rahmen = Edit-Cursor, orange = Playhead. EDIT öffnet STEP EDIT für Velocity, Accent und Step an/aus. ! markiert Accent, L Locks. A–D wählt Variation. Seitennavigation erst bei mehr als 16 Steps. MUTE/SOLO für gewählte Spur; Mute hat Vorrang. ROLL: 1/16, 1/32, 1/64; Pads im PLAY antippen zum Umschalten; CLEAR/BACK/STOP beendet Rolls.

**ADV:** STEP: Probability 0–100%, Ratchet 1–8, positive Verzögerung 0–25%, COPY STEP. TRACK: Länge 1–64 oder INHERIT, Richtung Forward/Reverse/Ping Pong/Random, CHAIN OFF/AB/ABCD, COPY/CLEAR/RANDOM. Kürzere Länge erhält verdeckte Steps. LOCKS: sechs Seiten à vier Parameter. ON übernimmt Kitwert, Slider aktiviert Lock, OFF entfernt ihn. Werte 0–127. Locks auf inaktiven Steps erzeugen keine Hits. Locks gehören zum Pattern, nicht zum Kit. Ratchets nutzen den Snapshot des Triggers; Ausklänge können sich bei Patchwechsel ändern.

**REC:** OFF → STEP → LIVE → AUTO. STEP nimmt MIDI-Noten oder lange Drum-Taps auf und rückt den Cursor weiter. LIVE quantisiert auf die nächste zeitlich passende Step-Position. AUTO nur im Pattern-Modus: Regler/CCs schreiben Locks am tatsächlich abgespielten Step/Track. Kein neuer Hit, keine Interpolation, Kit unverändert. AUTO benötigt laufende Wiedergabe. Zum Löschen STOP + REC OFF, ADV LOCKS: STEP, TRK (Variation) oder TRK A–D; CLR pro Parameter oder CLEAR für gesamten Umfang, jeweils bestätigen. Spur-Löschung umfasst auch verdeckte Steps. Danach Pattern speichern.

**Pattern:** PATTERN/SONG öffnet Pattern Manager. P000–P127 mit Namensvorschau, LOAD und Bestätigung, SAVE/SAVE AS, RENAME, COPY/CLEAR VAR. Live LOAD wechselt am nächsten Variationsende (A, Step 1); Kit bleibt. Fehler behalten altes Pattern. CANCEL / QUEUE verwirft vorbereiteten Wechsel. Änderungen vor LOAD sichern.

**Song:** SONG öffnet Arranger. Pfeile S000–S127 zeigen SELECT mit Namen vor LOAD; aktiver Song bleibt unverändert. 1–16 Positionen, Pattern, Variation A–D/AB/ABCD, Wiederholungen, LOOP. SONG ON/OFF bei STOP. SETUP: KIT LIVE (Editor-Kit), SONG (ein Kit), POSITION (je Position); Tempo GLOBAL/PATTERN/POSITION, Swing GLOBAL/PATTERN. EXT Clock hat Vorrang. Live-Kit-/Strukturänderungen werden an musikalischen Grenzen übernommen; Strukturänderungen können das Arrangement neu beginnen lassen. Live LOAD: NEXT STEP, NEXT PAT oder NEXT SONG. Bei abweichender INT/EXT-Einstellung stoppt Wechsel absichtlich; neu starten. Bei fehlenden Referenzen bleibt alter Song erhalten oder PLAY wird blockiert. Song-Mute/Solo im PLAY ist temporär. Songs speichern Referenzen, keine Kopien der Kits/Patterns; referenzierte Inhalte separat speichern. Live-Variation über ROLL oder CC80 wirkt im Song einmalig.

**MIDI und System:** SEQ → MENU → MIDI SETUP / LEARN: CH, CLOCK OUT, PERF CC, RECALL, CC-Zuordnung und Empfangsquelle. Siehe MIDI_IMPLEMENTATION.md. RECALL ON: nach STOP und stabiler Auswahl mindestens sechs Sekunden vor Ausschalten warten; letzte gespeicherte/geladene Slots und Modus werden wiederhergestellt, nicht ungespeicherte Änderungen; kein Autostart. SYSTEM MONITOR zeigt Blockzeiten, XRUN, Speicher. RESET MAX setzt Messfenster zurück. PANIC stoppt und beendet Stimmen.

**SD:** SD-Stammordner `RTAL_DRUMTRONIQUE` mit KITS, PATTERNS und SONGS. Pattern V1/V2/V3 lesbar; SAVE wählt kleinstes verlustfreies Format (2.612 / 12.934 / 74.374 Bytes). Song V1–V5 lesbar, SAVE schreibt V5. Pattern-/Song-Save verifiziert temporäre Datei und versucht Rollback bei Fehler. Keine garantierte Stromausfallsicherheit auf FAT: Karte nicht während SAVE entfernen, Gerät nicht ausschalten. Bei FILE NOT FOUND, SIZE/READ/CRC/FORMAT/PSRAM ERROR Dateien/Backup prüfen. Vor Überschreiben sichern. Kompakte Factory Library verwenden.

## English

**MAIN and kits:** Select a drum, edit OSC/NOISE/MIX. Hold parameter title 1.5 seconds for help. CC14 also selects the drum. KIT Manager browses K000–K127 with name preview; LOAD, RENAME, SAVE and SAVE AS. Confirm when prompted; save edits before loading.

The three internal kits CLASSIC, TIGHT and INDUSTR match K000–K002 of the Factory Library (ten patches each, master 127). Without an SD card or when files are missing, these slots can be loaded in the KIT Manager or via MIDI Program Change (bank 0). Valid SD files and backups take priority; existing invalid files remain load errors. Saving requires SD; songs require their SD references.

**SEQ:** PLAY starts INT at step 1; STOP stops new triggers while tails decay. Tap tempo for SEQ SETUP: INT/EXT, 40–300 BPM, swing 0–45%, length 16/32/64. EXT shows smoothed BPM or WAIT. Changing clock source stops transport. Tap a drum to select, hold to audition. Colored steps are enabled; tap toggles (except REC STEP), hold selects. White outline = edit cursor, orange = playhead. EDIT opens STEP EDIT for velocity, accent and step on/off. ! marks accent, L locks. A–D selects variation. Page navigation appears beyond 16 steps. MUTE/SOLO apply to selected track; mute takes priority. ROLL: 1/16, 1/32, 1/64; tap pads during PLAY to toggle; CLEAR/BACK/STOP ends rolls.

**ADV:** STEP: probability 0–100%, ratchet 1–8, positive delay 0–25%, COPY STEP. TRACK: length 1–64 or INHERIT, forward/reverse/ping pong/random, chain OFF/AB/ABCD, copy/clear/random. Short lengths retain hidden steps. LOCKS: six pages of four parameters; ON initializes from kit, sliders enable lock, OFF clears it. Raw 0–127. Inactive steps do not trigger. Locks belong to patterns, not kits; ratchets reuse trigger snapshot, tails may change at patch transitions.

**REC:** OFF → STEP → LIVE → AUTO. STEP records MIDI notes or long drum taps and advances cursor. LIVE quantizes hits to nearest step. AUTO (pattern mode only) writes slider/mapped CC input as locks on actual playing step/track; no new hits, interpolation or kit editing. Requires active playback. Clear locks with STOP + REC OFF, ADV LOCKS scope STEP, TRK (variation) or TRK A–D; CLR per parameter or CLEAR for entire scope; confirm. Track clear includes hidden steps. Save pattern afterward.

**Pattern:** PATTERN/SONG opens Pattern Manager. Browse P000–P127 with name preview; LOAD and confirm, SAVE/SAVE AS, RENAME, COPY/CLEAR VAR. Live LOAD switches at next variation boundary (A, step 1), retaining kit; invalid loads retain previous pattern. CANCEL / QUEUE cancels prepared switch. Save edits first.

**Song:** SONG opens arranger. Browse S000–S127 with SELECT name preview; active song remains unchanged. 1–16 positions, pattern, variation A–D/AB/ABCD, repeats, LOOP. SONG ON/OFF requires STOP. SETUP: KIT LIVE (editor kit), SONG (one kit), POSITION (per position); tempo GLOBAL/PATTERN/POSITION, swing GLOBAL/PATTERN. EXT overrides tempo. Live kit/structural changes are prepared and installed at musical boundaries; structural edits may restart arrangement. Live LOAD offers NEXT STEP, NEXT PAT, NEXT SONG. Different stored clock source stops transport; restart explicitly. Missing references retain old song or block PLAY. Live song mute/solo is temporary. Songs store references, not copies; save referenced kits/patterns separately. ROLL variation or CC80 overrides next song variation once.

**MIDI and system:** SEQ → MENU → MIDI SETUP / LEARN: channel, CLOCK OUT, PERF CC, RECALL, Learn and source monitor. See MIDI_IMPLEMENTATION.md. RECALL ON: wait at least six seconds after STOP and stable selection before powering off; saved/loaded slots and mode return, not unsaved edits; no auto-play. SYSTEM MONITOR displays timing, XRUN and memory. RESET MAX resets measurement window. PANIC stops and silences voices.

**SD:** Use SD root folder `RTAL_DRUMTRONIQUE` with KITS, PATTERNS and SONGS. Patterns V1–V3 load; SAVE selects smallest lossless format (2,612 / 12,934 / 74,374 bytes). Songs V1–V5 load, SAVE writes V5. Pattern/song writes verify temporary files and attempt rollback on errors, not guaranteed power-loss atomicity on FAT. Never power off or remove SD during SAVE. Check files/backups for file, size, read, CRC, format or PSRAM errors. Back up before overwriting. Use the compact Factory Library.

## GUI gallery / GUI-Übersicht

### Main

![main.jpg](assets/gui/main.jpg)

### Sequencer

![sequencer.jpg](assets/gui/sequencer.jpg)

### Sequencer Menu

![menu.jpg](assets/gui/menu.jpg)

### SEQ SETUP

![seq-setup.jpg](assets/gui/seq-setup.jpg)

### ADV STEP

![advanced-step.jpg](assets/gui/advanced-step.jpg)

### Live Drum Rolls

![roll.jpg](assets/gui/roll.jpg)

### Pattern Manager

![pattern-manager.jpg](assets/gui/pattern-manager.jpg)

### Song Arranger

![song-arranger.jpg](assets/gui/song-arranger.jpg)

### Song Kit & Tempo

![song-setup.jpg](assets/gui/song-setup.jpg)

### Midi

![midi.jpg](assets/gui/midi.jpg)

### System Monitor

![system-monitor.jpg](assets/gui/system-monitor.jpg)


## SOUND MATCHER PROFESSIONAL (DE / EN)

### DE

DRUMTRONIQUE SOUND MATCHER PROFESSIONAL ist ein separates Windows-Werkzeug für die Entwicklung synthetischer Drum-Klänge aus WAV-Referenzen. Es ergänzt DRUMTRONIQUE V1.0.0 FINAL, ohne Samples in der Hardware abzuspielen. Die Oberfläche trägt V1.0.0 RC3; das neueste verfügbare Quellarchiv ist RC6 RESEARCH (mit unverändertem RC3-Studio und separater Dual-Square-Forschung).

Open WAV → Instrument auto oder passendes Profil (z. B. cowbell) → Quality → Analyze & optimize. Quick = 2, Standard = 25, High = 150 globale Generationen pro Suchlauf; drei Läufe plus lokale Verfeinerung. High erneut starten, wenn Quick noch nicht überzeugt. PROGRESS/ETA_GLOBAL schätzt nur die globale Suche, nicht die gesamte Laufzeit. Cancel beendet den Suchprozess. Während der Suche gezeigte Nullwerte sind keine fertigen Patches.

Nach Abschluss Match 1–3 (bis zu drei unterschiedliche Kandidaten) auswählen. Play original spielt die aufbereitete Referenz, Play match rendert die aktuellen 24 Reglerwerte neu. RMS A/B spielt gespeicherte, RMS-abgeglichene Original-/Match-Paare; manuelle Änderungen wirken darauf nicht. Open plots zeigt Spectrum.png und Envelope.png. Niedriger Loss ist besser innerhalb desselben Profils, aber keine Prozentangabe oder Garantie für subjektive Ähnlichkeit.

Zuerst RTD-Kompatibilitätspatch für den Matcher anwenden und die Windows-EXE neu bauen (siehe separates Patch-Paket). Danach Use existing RTD wählen und eine Kopie des gewünschten FINAL-Kits importieren (z. B. K001.rtd). Zielkanal 1–10, freien Slot 0–127 und ASCII-Kitname (1–23 Zeichen) einstellen. Export RTD schreibt Kxxx.rtd und prüft CRC. Bestehende Ausgabedateien werden nicht überschrieben. Auf dem PC zunächst in einen separaten Ordner exportieren, SD sichern und die Datei nach /RTAL_DRUMTRONIQUE/KITS/ kopieren. Im KIT Manager laden oder CC32=0 und PC=Slot senden. Anschließend auf der Hardware abhören.

Wichtig: Ungepatchtes RC3/RC6 verwendet RTDK, FINAL erwartet RDTK. Der separate kit.py-Patch liest beide Kennungen und schreibt RDTK; vor Import/Export installieren. Die internen Factory-Vorlagen des PC-Matchers stammen noch aus der Acht-Patch-Zuordnung (8 + wiederholte letzte 2 Patches). Sie entsprechen nicht den korrigierten internen FINAL-Kits. Use existing RTD / Import RTD erhält die neun nicht bearbeiteten Klangprogramme und den Master-Wert aus der FINAL-Bibliothek. Batch verwendet dagegen die ältere TIGHT-Basis, sofern nicht per CLI eine andere interne Vorlage gewählt wird; exportierte Kits daher überprüfen und bei Bedarf im Kit Builder aus einer FINAL-Vorlage nachbauen. Batch-Kategorien und feste Hardware-Kanalnamen stimmen nicht vollständig überein.

Import RTD lädt ein vollständiges Basis-Kit. WAV weist den zehn Zeilen Referenzen zu; Edit bearbeitet alle 24 Parameter, Original und Preview dienen der Kontrolle. Quality wählen, Optimize all startet die zugewiesenen Sounds nacheinander; nicht zugewiesene Zeilen behalten ihre bisherigen Basis- oder Editwerte. Save project speichert Projektversion 2 inklusive WAV-Daten und SHA-256; Open project lädt und prüft diese. Name und Slot setzen, Export RTD erstellt ein komplettes Kit.

Input und Output über Browse wählen (getrennte Verzeichnisse). Workers (Standard 2), Iterations (25 in der GUI), Slot (Startslot 0) einstellen. Falls die Start-/Cancel-Schaltflächen wie auf der Aufnahme nicht sichtbar sind, Fenster vergrößern oder die Kommandozeile verwenden. Start / resume batch verarbeitet WAV-Dateien rekursiv, dedupliziert Berechnungen nach Inhalt und verwendet Dateinamen-/Audioheuristiken. Identische Dateien teilen die Berechnung, können aber mehrere Zuordnungen ergeben. Fertige Jobs werden gecacht; keine Wiederaufnahme mitten in einer Optimierung. summary.json enthält Zuweisungen, Fehler und Konflikte. Stoppt bei Slotgrenze 127; vorhandene abweichende RTD-Dateien werden nicht überschrieben.

### EN

DRUMTRONIQUE SOUND MATCHER PROFESSIONAL is a separate Windows sound-design tool for approximating reference WAVs with synthesized drum patches. It complements DRUMTRONIQUE V1.0.0 FINAL without playing samples on the hardware. The interface identifies itself as V1.0.0 RC3; the latest available source archive is RC6 RESEARCH (unchanged RC3 Studio plus separate Dual Square research).

Open WAV → Instrument auto or an appropriate profile (e.g. cowbell) → Quality → Analyze & optimize. Quick = 2, Standard = 25, High = 150 global generations per search run; three runs plus local refinement. Rerun with High if Quick is not convincing. PROGRESS/ETA_GLOBAL estimates only the global search, not total duration. Cancel stops the search process. Zero values shown while optimizing are not finished patches.

After completion, select Match 1–3 (up to three distinct candidates). Play original plays the prepared reference; Play match rerenders the current 24 controls. RMS A/B plays stored RMS-matched original/match pairs; manual edits do not affect those files. Open plots displays Spectrum.png and Envelope.png. Lower loss is better within the same profile, not a percentage or a guarantee of subjective similarity.

First apply the separate Matcher RTD compatibility patch and rebuild the Windows executable. Then select Use existing RTD and import a copy of the desired FINAL kit (e.g. K001.rtd). Set target channel 1–10, unused slot 0–127 and ASCII kit name (1–23 characters). Export RTD writes Kxxx.rtd and checks CRC. Existing output files are not overwritten. Export to a separate PC folder first, back up the SD card and copy the file to /RTAL_DRUMTRONIQUE/KITS/. Load via KIT Manager or send CC32=0 and PC=slot. Audition on the hardware.

Important: unpatched RC3/RC6 uses RTDK; FINAL expects RDTK. The separate kit.py patch reads both markers and writes RDTK; install it before import/export. The PC matcher’s built-in factory templates still use the older eight-patch mapping (8 plus a repeat of the final 2 patches). They do not match the aligned internal FINAL kits. Use existing RTD / Import RTD preserves the nine untouched patches and the master value from the FINAL library. Batch uses the older TIGHT base unless another internal template is selected via CLI; check exported kits and reconstruct from a FINAL template in Kit Builder if needed. Batch categories do not fully match the fixed hardware channel labels.

Import RTD loads a full base kit. WAV assigns references to the ten rows; Edit changes all 24 parameters, Original and Preview audition the result. Select Quality and Optimize all to process assigned sounds sequentially; unassigned rows retain their existing base or edited values. Save project stores version 2 projects with embedded WAV data and SHA-256; Open project restores and checks them. Set name and slot, then Export RTD to create a complete kit.

Choose separate Input and Output directories via Browse. Set Workers (default 2), Iterations (25 in the GUI) and Slot (starting slot 0). If the Start/Cancel buttons are not visible as in the screenshot, enlarge the window or use the command line. Start / resume batch scans WAV files recursively, deduplicates computation by content and uses filename/audio heuristics. Identical files share computation but can produce multiple assignments. Completed jobs are cached; there is no mid-optimization checkpoint. summary.json contains assignments, errors and conflicts. Export stops at slot 127; existing different RTD files are never overwritten.

![Studio](assets/sound-matcher/studio.jpg)

![Kit Builder](assets/sound-matcher/kit-builder.jpg)

![Batch Converter](assets/sound-matcher/batch.jpg)

- [Sound Matcher Manual (DE, PDF)](docs/DRUMTRONIQUE_Sound_Matcher_Manual_DE.pdf)
- [Sound Matcher Manual (EN, PDF)](docs/DRUMTRONIQUE_Sound_Matcher_Manual_EN.pdf)
- [Sound Matcher guide / overview](SOUND_MATCHER.md)
