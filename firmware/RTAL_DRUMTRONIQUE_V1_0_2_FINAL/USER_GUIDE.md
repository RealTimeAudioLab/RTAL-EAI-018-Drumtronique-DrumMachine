# DRUMTRONIQUE — Bedienung / User guide

**V1.0.2 FINAL**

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


## Companion Sound Matcher / Ergänzender Sound Matcher
EN: The separate Windows Sound Matcher is available on the [project Releases page](https://github.com/RealTimeAudioLab/RTAL-EAI-018-Drumtronique-DrumMachine/releases). Extract the complete Windows ZIP including `_internal`. RC7 FIX1 supersedes the older RC3/RC6 RTD export workaround; the RC7 FIX1 binary was identified during the release audit as writing the correct `RDTK` identifier. Use existing RTD kits as a starting point. Hardware import/export validation remains outstanding. Dual Square is experimental on the PC and is not supported by this firmware. No direct MIDI/SysEx transfer.

DE: Der Sound Matcher für Windows steht separat unter [Releases](https://github.com/RealTimeAudioLab/RTAL-EAI-018-Drumtronique-DrumMachine/releases) bereit. Das vollständige ZIP inklusive `_internal` entpacken. RC7 FIX1 ersetzt den früheren RTD-Export-Workaround für RC3/RC6; laut Release-Audit schreibt die EXE bereits `RDTK`. Vorhandene RTD-Kits als Vorlage verwenden. Der Import-/Export-Hardwaretest steht noch aus. Dual Square ist experimentell auf dem PC und nicht Teil dieser Firmware. Kein direkter MIDI-/SysEx-Transfer.


## V1.0.1 FINAL

DE: Wartungsrelease mit RTD-Werteprüfung, sicherer Kit-Speicherung, Kit-Transaktionsnummern, Recall interner Kits und USB-TX-Fehleranzeige. DSP und Dateiformate unverändert. RC1 wurde am 1. Dezember 2026 vom Anwender als funktionsfähig bestätigt; FINAL ändert keine Programmlogik. Eine dokumentierte Einzelprüfung aller Hardwaretests liegt nicht vor.

EN: Maintenance release with RTD value validation, safe kit publication, kit transfer transaction IDs, internal kit recall and USB TX drop monitoring. No DSP or file format change. The user confirmed RC1 operational on 1 December 2026; FINAL changes no program logic. Individual hardware test results are not documented.

## V1.0.2 FINAL – Pattern & Song Browse Auto-Repeat

DE: Im PATTERN MANAGER und im SONG SELECT reagieren beide Auswahlpfeile sofort beim Drücken. Gedrückt halten zählt automatisch weiter, Loslassen stoppt ohne zusätzlichen Schritt. P000/P127 und S000/S127 laufen wie bisher zyklisch um. Nur die Vorauswahl und Namensvorschau ändern sich; LOAD/SAVE benötigen weiterhin die bestehenden Bestätigungen. Eine offene Bestätigung wird bei neuer Auswahl verworfen. Wiederholrate wie beim KIT Manager (LVGL-Einstellungen).

EN: Both slot arrows in PATTERN MANAGER and SONG SELECT step immediately on press and repeat while held. Release stops without an extra step. Slots wrap at 0/127 as before. Browsing changes only selection and preview; LOAD/SAVE still require the existing confirmations. A new selection cancels any armed confirmation. Repeat timing matches the KIT Manager (LVGL settings).

RC1 was confirmed operational by the user on 2 December 2026; FINAL changes only release identification. Individual hardware test results and a separate FINAL target build are not documented. / RC1 wurde am 2. Dezember 2026 vom Anwender als funktionsfähig bestätigt; FINAL ändert nur die Versionskennung. Einzelresultate und ein separater FINAL-Zielbuild sind nicht dokumentiert.
