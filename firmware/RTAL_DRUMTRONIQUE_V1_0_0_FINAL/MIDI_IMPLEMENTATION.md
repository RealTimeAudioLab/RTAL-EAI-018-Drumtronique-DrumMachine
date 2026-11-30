# DRUMTRONIQUE — MIDI implementation

**V1.0.0 FINAL**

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
The separate Windows application SOUND MATCHER PROFESSIONAL (RC3 GUI; RC6 RESEARCH adds a separate Dual Square renderer) exports RTD kits. Apply the separate RTD compatibility patch to kit.py and rebuild the Windows app before FINAL kit import/export: unpatched RC3/RC6 uses RTDK, FINAL expects RDTK. Import an existing FINAL RTD kit to preserve its other channels. No direct MIDI/SysEx transfer. See SOUND_MATCHER.md and DE/EN Sound Matcher manuals in DOCUMENTATION REV3.

Vor dem Import/Export den separaten RTD-Kompatibilitätspatch anwenden und die Windows-EXE neu bauen. Vorhandenes FINAL-Kit importieren, um die übrigen Kanäle zu erhalten. Dual Square ist separate Forschung und nicht Teil der FINAL-Firmware.
