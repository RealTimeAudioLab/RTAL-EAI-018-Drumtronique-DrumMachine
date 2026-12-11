# RealTimeAudioLab DRUMTRONIQUE — V1.0.2 FINAL

**Release: 2. Dezember 2026 / 2 December 2026**

Deutsch | English below

DRUMTRONIQUE ist ein eigenständiger, zehnkanaliger Drum-Synthesizer und Performance-Sequencer für ESP32-S3. Die Klänge werden in Echtzeit synthetisiert. Das Projekt basiert auf der Drum-Synthese des Open-Source-Projekts **drumtonic** von **Federico Ciapi (fc79)** und erweitert sie um eine neue Hardwareplattform, Touch-Bedienung, SD-Verwaltung, Sequencing, Song-Arrangement und MIDI-Integration.

**Entwicklung und Portierung:** [RealTimeAudioLab](https://github.com/RealTimeAudioLab). Unser besonderer Dank gilt Federico Ciapi für die Veröffentlichung seiner hervorragenden Drum-Engine und die Möglichkeit, darauf aufzubauen. [Credits und Lizenz](CREDITS.md).

## Funktionen
- Zehn Drum-Kanäle mit jeweils 24 Soundparametern; 44,1 kHz, 256 Frames pro Audioblock.
- 480 × 272 Touch-GUI, Sound-Editor, MIDI Learn, integrierte System- und MIDI-Anzeige.
- 128 Kit-, 128 Pattern- und 128 Song-Slots; mitgelieferte Factory Library: 128 Kits, 128 Patterns, 16 Songs (separates SD-Paket).
- Vier Variationen, 16/32/64 Steps, unabhängige Spurlängen, Probability, Ratchet, Microtiming, 24 Parameter-Locks je Step, STEP/LIVE/AUTO-Recording, Mute/Solo und Rolls.
- Song-Arranger mit bis zu 16 Positionen, Kit-/Tempo-/Swing-Modi und musikalisch quantisiertem Live-Wechsel.
- DIN MIDI und USB MIDI Device; kein USB MIDI Host. Clock/Transport-Ausgabe, keine Sequencer-Noten- oder CC-Ausgabe, kein SysEx.

Die drei internen Kits CLASSIC, TIGHT und INDUSTR entsprechen K000–K002 der Factory Library (je zehn Patches, Master 127). Ohne SD-Karte oder bei fehlenden Dateien können diese Slots im KIT Manager oder per MIDI Program Change (Bank 0) geladen werden. Gültige SD-Dateien und Backups haben Vorrang; vorhandene ungültige Dateien bleiben Ladefehler. Ohne SD ist Speichern nicht möglich; Songs benötigen ihre SD-Referenzen.

## Installation
1. Arduino IDE 2.3.10, Espressif Arduino-ESP32 3.3.11; Bibliotheken LVGL 8.4, Arduino_GFX_Library und TAMC_GT911. Die vorhandene `lv_conf.h` entsprechend der LVGL-Installation verwenden.
2. Gleichnamigen Sketch-Ordner und INO-Datei gemeinsam belassen. Ziel: JC4827W543 / ESP32-S3, 240 MHz, OPI PSRAM (8 MB auf der verwendeten Plattform). Flash-/Partitions- und Upload-Einstellungen des eigenen Boards beibehalten.
3. USB Mode **USB-OTG (TinyUSB)**; **USB CDC On Boot: Disabled**; DFU/MSC On Boot: Disabled. Native USB-Datenverbindung verwenden (GPIO19 D−, GPIO20 D+). USB-MIDI benötigt keinen zusätzlichen Arduino-MIDI-Treiber. Bei fehlendem Upload-Port Bootloader per BOOT/RESET aufrufen.
4. SD-Karte sichern. Den Ordner `RTAL_DRUMTRONIQUE` aus der separaten Factory Library direkt in das Stammverzeichnis kopieren. Bestehende eigene Daten nicht überschreiben.
5. Kompilieren, flashen und nach dem Neustart MIDI-Empfang, Audioausgabe sowie Zugriff auf Kits, Patterns und Songs prüfen. Dieses Release enthält den vollständigen Firmwarequellcode, keine vorkompilierte Binärdatei.

## Hardware
JC4827W543, NV3041A QSPI, GT911 Touch, PCM5102A. I2S BCLK GPIO16, LRCK GPIO15, DOUT GPIO7; DIN RX GPIO17, TX GPIO18 (31.250 Baud); SD SPI SCK12/MISO13/MOSI11/CS10, 8 MHz. Vollständige Display-/Touch-/Reset-Pins siehe `PINS_JC4827W543.h`. Der Sketch setzt die vorhandene GPIO5-Display-Reset-Modifikation voraus (siehe Pin-Header). Keine Pinänderung durch dieses Paket.

## Dokumentation
[Bedienung (DE/EN)](USER_GUIDE.md) · [MIDI Implementation](MIDI_IMPLEMENTATION.md) · [Credits](CREDITS.md) · [GPL-3.0-only](LICENSE) · [Original licensing notices](ORIGINAL_LICENSING.md)

---

## English
DRUMTRONIQUE is a standalone ten-channel real-time drum synthesizer and performance sequencer for the ESP32-S3. It builds upon Federico Ciapi’s open-source drumtonic drum engine and adds a dedicated hardware port, touchscreen editing, SD storage, advanced sequencing, song arrangement and DIN/USB MIDI integration. Developed and extended by [RealTimeAudioLab](https://github.com/RealTimeAudioLab). Special thanks to [Federico Ciapi (fc79)](https://github.com/fc79) for sharing the original engine.

Use Arduino IDE 2.3.10, Arduino-ESP32 3.3.11, LVGL 8.4, Arduino_GFX_Library and TAMC_GT911. Keep the matching sketch directory and INO, existing flash/partition/upload settings and OPI PSRAM. Select USB-OTG (TinyUSB), USB CDC On Boot Disabled, DFU/MSC disabled. Use native USB for MIDI; enter the ROM bootloader if necessary for uploading. Back up the SD card. Copy the `RTAL_DRUMTRONIQUE` folder from the separate Factory Library to the SD root. Do not overwrite personal data. See the German hardware pin list above and the bilingual user guide. Compile, upload and verify MIDI reception, audio output and access to kits, patterns and songs after reboot. This release contains the complete firmware source; no compiled firmware binary is supplied.

The three internal kits CLASSIC, TIGHT and INDUSTR match K000–K002 of the Factory Library (ten patches each, master 127). Without an SD card or when files are missing, these slots can be loaded in the KIT Manager or via MIDI Program Change (bank 0). Valid SD files and backups take priority; existing invalid files remain load errors. Saving requires SD; songs require their SD references.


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
