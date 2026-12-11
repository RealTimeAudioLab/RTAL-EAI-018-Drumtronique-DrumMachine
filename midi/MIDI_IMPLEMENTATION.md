# DRUMTRONIQUE — MIDI implementation

**V1.0.2 FINAL · REV5**

DIN MIDI 31,250 baud and USB MIDI 1.0 Device (cable 0). OMNI by default; CH selects OMNI or 1–16. Shared channel filter, edit selection, Learn and performance engine. Realtime is channel independent. USB Host, MIDI Thru, USB audio, sequencer note TX, CC feedback and SysEx are not implemented.

| Input | Function |
|---|---|
| Note On 53–62 | BD, SD, CP, CH, OH, LT, MT, HT, RS, CY; velocity 1–127 |
| Note Off / Note On velocity 0 | No new trigger; one-shot tails continue |
| CC7 | Master level |
| CC14 | Select drum for editing, GUI follows selection |
| CC32 0/1/2 | PC bank: kits/patterns/songs |
| PC 0–127 | Load/queue selected bank slot |
| CC120 | Panic: stop and silence voices |
| CC123 | Stop new sequencer hits, let tails decay |
| F8 | External MIDI clock (24 PPQN) |
| FA / FB / FC | EXT: start on first F8, continue, stop |

CC14 maps `floor(value * 10 / 128)` to zero-based drum index:

| Drum | Values |
|---|---|
| BD | 0–12 |
| SD | 13–25 |
| CP | 26–38 |
| CH | 39–51 |
| OH | 52–63 |
| LT | 64–76 |
| MT | 77–89 |
| HT | 90–102 |
| RS | 103–115 |
| CY | 116–127 |

## Factory parameter CC mapping

| Parameter | CC | Input range |
|---|---:|---|
| WAVE | 106 | 0–127 |
| FREQ | 109 | 0–127 |
| PITCH MODE | 110 | 0–127 |
| PITCH AMT | 111 | 0–127 |
| PITCH RATE | 112 | 0–127 |
| OSC ATTACK | 115 | 0–127 |
| OSC DECAY | 118 | 0–127 |
| OSC VEL | 119 | 0–127 |
| FILTER | 75 | 0–127 |
| NOISE FREQ | 76 | 0–127 |
| NOISE Q | 86 | 0–127 |
| NOISE ENV | 89 | 0–127 |
| NOISE ATT | 90 | 0–127 |
| NOISE DEC | 77 | 0–127 |
| NOISE STEREO | 78 | 0–127 |
| NOISE VEL | 22 | 4–103 (scaled to 0–127) |
| MIX | 23 | 0–127 |
| DISTORTION | 30 | 0–127 |
| EQ FREQ | 28 | 0–127 |
| EQ GAIN | 52 | 0–127 |
| LEVEL | 29 | 0–127 |
| PAN | 102 | 0–127 |
| CHOKE | 103 | 0–127 |
| PHASE | 105 | 0–127 |

Learn: select parameter, activate LEARN and send an unassigned CC. Protected/duplicate assignments are rejected. Mapping is global and persisted in NVS. A remapped NOISE VEL uses the normal 0–127 range when no longer mapped to CC22. RESET CC MAP restores defaults.

## Performance CC (PERF CC ON)

| CC | Function |
|---|---|
| 80 | 0–3 selects A–D; one-shot override during a song |
| 81 / 82 / 83 | Toggle selected drum mute / solo / roll |
| 84 | Cycle roll rate |
| 85 | ≥64 start internal transport, <64 stop |
| 87 | Cycle recording mode |

CC81–84 and CC87 act on a rising edge crossing 64. EXT clock uses the first active DIN/USB realtime source; a different source is accepted after 600 ms silence or a clock-mode change. Use one clock master. For deliberate source changes stop the old sender, wait at least 600 ms, then start the new sender. INT with CLOCK OUT ON transmits F8 (including STOP) and FA/FC to DIN and USB. EXT does not echo incoming messages. Continue is RX only. Clock output is task-timed, not sample-accurate. After USB reconnect, stop/start to align phase. No outbound note/parameter data. See USER_GUIDE.md for recording and recall.


## Companion Sound Matcher / Ergänzender Sound Matcher
EN: The separate Windows Sound Matcher is available on the [project Releases page](https://github.com/RealTimeAudioLab/RTAL-EAI-018-Drumtronique-DrumMachine/releases). Extract the complete Windows ZIP including `_internal`. RC7 FIX1 supersedes the older RC3/RC6 RTD export workaround; the RC7 FIX1 binary was identified during the release audit as writing the correct `RDTK` identifier. Use existing RTD kits as a starting point. Hardware import/export validation remains outstanding. Dual Square is experimental on the PC and is not supported by this firmware. No direct MIDI/SysEx transfer.

DE: Der Sound Matcher für Windows steht separat unter [Releases](https://github.com/RealTimeAudioLab/RTAL-EAI-018-Drumtronique-DrumMachine/releases) bereit. Das vollständige ZIP inklusive `_internal` entpacken. RC7 FIX1 ersetzt den früheren RTD-Export-Workaround für RC3/RC6; laut Release-Audit schreibt die EXE bereits `RDTK`. Vorhandene RTD-Kits als Vorlage verwenden. Der Import-/Export-Hardwaretest steht noch aus. Dual Square ist experimentell auf dem PC und nicht Teil dieser Firmware. Kein direkter MIDI-/SysEx-Transfer.


## V1.0.1 FINAL

DE: Wartungsrelease mit RTD-Werteprüfung, sicherer Kit-Speicherung, Kit-Transaktionsnummern, Recall interner Kits und USB-TX-Fehleranzeige. DSP und Dateiformate unverändert. RC1 wurde am 1. Dezember 2026 vom Anwender als funktionsfähig bestätigt; FINAL ändert keine Programmlogik. Eine dokumentierte Einzelprüfung aller Hardwaretests liegt nicht vor.

EN: Maintenance release with RTD value validation, safe kit publication, kit transfer transaction IDs, internal kit recall and USB TX drop monitoring. No DSP or file format change. The user confirmed RC1 operational on 1 December 2026; FINAL changes no program logic. Individual hardware test results are not documented.

![MIDI setup – historical GUI visualization](../assets/gui/midi.jpg)

[Controller chart PDF](DRUMTRONIQUE_MIDI_Implementation_Chart.pdf) · [XLSX](DRUMTRONIQUE_MIDI_Implementation_Chart.xlsx)

V1.0.2 leaves MIDI mappings unchanged. Default sound CC mapping: `DT_MidiConfig.h`.
