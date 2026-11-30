# RealTimeAudioLab DRUMTRONIQUE

**V1.0.0 FINAL · 28 November 2026 · GPL-3.0-only · Documentation REV3**

*Real-time drum synthesis · Advanced sequencing · Live performance*

![DRUMTRONIQUE enclosure visualization and MAIN sound editor](assets/gui/device-front.jpg)

DRUMTRONIQUE is an independent, standalone ten-channel drum synthesizer and performance sequencer for the ESP32-S3. Its sounds are generated in real time by the synthesis engine, rather than played back from sample libraries. It combines a dedicated touch interface with advanced sequencing, song arrangement, parameter automation and DIN / USB MIDI.

**Original synthesis engine:** [Federico Ciapi (fc79)](https://github.com/fc79), [drumtonic](https://github.com/fc79/drumtonic). Our sincere thanks and appreciation go to Federico for his excellent engine and for making its source available under the GPL. His work is the sonic foundation of this instrument. **Port and extensions:** [RealTimeAudioLab](https://github.com/RealTimeAudioLab). See [Credits](CREDITS.md) and [original licensing notices](ORIGINAL_LICENSING.md).

## Highlights

| Synthesis & hardware | Sequencing & performance | Storage & MIDI |
|---|---|---|
| 10 independent drum channels | 4 variations per pattern | 128 kit slots |
| 24 parameters per drum | 16/32/64 steps, polymetric tracks | 128 pattern slots |
| 44.1 kHz / 256 frames | Probability, ratchets, microtiming | 128 song slots |
| 480 × 272 touch interface | 24 parameter locks per step | Factory: 128 kits, 128 patterns, 16 songs |
| Dual-core ESP32-S3 | STEP/LIVE/AUTO recording | DIN MIDI and USB MIDI Device |
| Oscillator, noise, filter, EQ, drive | Song arranger, live queues, rolls | MIDI Learn, CRC and safe storage |

## Documentation

- [Sound Matcher Manual (DE, PDF)](docs/DRUMTRONIQUE_Sound_Matcher_Manual_DE.pdf)
- [Sound Matcher Manual (EN, PDF)](docs/DRUMTRONIQUE_Sound_Matcher_Manual_EN.pdf)
- [Sound Matcher guide / overview](SOUND_MATCHER.md)

- [Bedienungshandbuch (DE, PDF)](docs/DRUMTRONIQUE_V1_0_0_Manual_DE.pdf)
- [User Manual (EN, PDF)](docs/DRUMTRONIQUE_V1_0_0_Manual_EN.pdf)
- [DSP Architecture & Performance Analysis (DE, PDF)](docs/DRUMTRONIQUE_V1_0_0_DSP_Architecture_Performance_DE.pdf)
- [DSP Architecture & Performance Analysis (EN, PDF)](docs/DRUMTRONIQUE_V1_0_0_DSP_Architecture_Performance_EN.pdf)
- [Quick user guide (DE/EN)](USER_GUIDE.md)
- [MIDI implementation](MIDI_IMPLEMENTATION.md)
- [Credits](CREDITS.md) · [GPL license](LICENSE)

## Interface tour

The enclosure and eleven interface illustrations below are retouched visualizations supplied by RealTimeAudioLab; they are for presentation and may differ in styling or proportions from the live display. The MIDI and system-monitor illustrations are also retouched visualizations. Original reference photographs are also available in [assets/hardware](assets/hardware/).

### Sound editor

Select one of ten drum channels. Edit oscillator, noise and mix parameters with a four-slider layout; hold parameter labels for contextual help.

![Sound editor](assets/gui/main.jpg)

### Step sequencer

Program rhythm variations, mute or solo tracks, choose recording mode and access live tools. Step navigation appears only when multiple pages are needed.

![Step sequencer](assets/gui/sequencer.jpg)

### Sequencer menu

Timing, MIDI and diagnostics are grouped separately to keep the performance surface clear.

![Sequencer menu](assets/gui/menu.jpg)

### Timing setup

Set internal or external clock, BPM, swing and pattern length.

![Timing setup](assets/gui/seq-setup.jpg)

### Advanced sequencing

Shape individual hits with probability, ratchets and positive microtiming; separate TRACK and LOCKS tabs handle polymetry and automation.

![Advanced sequencing](assets/gui/advanced-step.jpg)

### Pattern manager

Browse by name, load, save, rename and prepare live pattern changes.

![Pattern manager](assets/gui/pattern-manager.jpg)

### Song arranger

Build arrangements of up to 16 positions. Browse song names before loading; the active song remains separate.

![Song arranger](assets/gui/song-arranger.jpg)

### Song kit and tempo

Choose kit, tempo and swing sources and the live transition boundary.

![Song kit and tempo](assets/gui/song-setup.jpg)

### Live rolls

Trigger synchronized rolls and live variation overrides.

![Live rolls](assets/gui/roll.jpg)

### MIDI setup and learn

Shared DIN and USB MIDI, channel filter, persistent mapping, clock output and performance CCs.

![MIDI setup and learn](assets/gui/midi.jpg)

### System monitor

Inspect DSP and work timing, free memory, XRUN and drop counters. The image is one observed measurement window, not a maximum-load guarantee.

![System monitor](assets/gui/system-monitor.jpg)

## Companion Windows application: SOUND MATCHER PROFESSIONAL

DRUMTRONIQUE SOUND MATCHER PROFESSIONAL is a separate Windows sound-design tool for approximating reference WAVs with synthesized drum patches. It complements DRUMTRONIQUE V1.0.0 FINAL without playing samples on the hardware. The interface identifies itself as V1.0.0 RC3; the latest available source archive is RC6 RESEARCH (unchanged RC3 Studio plus separate Dual Square research).

![Professional launcher](assets/sound-matcher/launcher.jpg)

### Sound Matcher Studio

The launcher opens Sound Matcher Studio (single sound), Ten-channel Kit Builder (ten channels), or Batch Converter (WAV folders). The PC performs the computational search; the hardware receives only native synthesis parameters in an RTD kit. Open WAV → Instrument auto or an appropriate profile (e.g. cowbell) → Quality → Analyze & optimize. Quick = 2, Standard = 25, High = 150 global generations per search run; three runs plus local refinement. Rerun with High if Quick is not convincing. PROGRESS/ETA_GLOBAL estimates only the global search, not total duration. Cancel stops the search process. Zero values shown while optimizing are not finished patches.

![Sound Matcher Studio](assets/sound-matcher/studio.jpg)

![High-quality analysis in progress](assets/sound-matcher/analysis.jpg)

### Ten-channel Kit Builder

Import RTD loads a full base kit. WAV assigns references to the ten rows; Edit changes all 24 parameters, Original and Preview audition the result. Select Quality and Optimize all to process assigned sounds sequentially; unassigned rows retain their existing base or edited values. Save project stores version 2 projects with embedded WAV data and SHA-256; Open project restores and checks them. Set name and slot, then Export RTD to create a complete kit.

![Kit Builder](assets/sound-matcher/kit-builder.jpg)

### Batch Converter

Choose separate Input and Output directories via Browse. Set Workers (default 2), Iterations (25 in the GUI) and Slot (starting slot 0). If the Start/Cancel buttons are not visible as in the screenshot, enlarge the window or use the command line. Start / resume batch scans WAV files recursively, deduplicates computation by content and uses filename/audio heuristics. Identical files share computation but can produce multiple assignments. Completed jobs are cached; there is no mid-optimization checkpoint. summary.json contains assignments, errors and conflicts. Export stops at slot 127; existing different RTD files are never overwritten.

![Batch Converter](assets/sound-matcher/batch.jpg)

**Compatibility:** Important: unpatched RC3/RC6 uses RTDK; FINAL expects RDTK. The separate kit.py patch reads both markers and writes RDTK; install it before import/export. The PC matcher’s built-in factory templates still use the older eight-patch mapping (8 plus a repeat of the final 2 patches). They do not match the aligned internal FINAL kits. Use existing RTD / Import RTD preserves the nine untouched patches and the master value from the FINAL library. Batch uses the older TIGHT base unless another internal template is selected via CLI; check exported kits and reconstruct from a FINAL template in Kit Builder if needed. Batch categories do not fully match the fixed hardware channel labels.

**Research:** RC6 RESEARCH contains a separate C implementation of the B0_ORIGINAL Dual Square sound family investigated in RC5. Two soft-clipped square oscillators tanh(5·sin φ), a weighted mix, one-pole low-pass and exponential decay form the sound. The user preferred B0_ORIGINAL in earlier listening comparisons. This research renderer is NOT integrated into the Studio optimizer, RTD format or ESP32 FINAL firmware.

See [SOUND_MATCHER.md](SOUND_MATCHER.md) and the bilingual manuals for installation, workflows and exact algorithm details. The Windows tool is separate from the FINAL firmware release.

## Build and installation

### Requirements

| Component | Configuration |
|---|---|
| Target | JC4827W543 / ESP32-S3, 240 MHz, OPI PSRAM (8 MB on the tested platform) |
| Display / touch | NV3041A QSPI 480 × 272 / GT911 |
| Audio DAC | PCM5102A, I2S BCLK GPIO16, LRCK GPIO15, DOUT GPIO7 |
| DIN MIDI | RX GPIO17, TX GPIO18, 31,250 baud |
| SD | SPI SCK12 / MISO13 / MOSI11 / CS10, 8 MHz |
| Toolchain | Arduino IDE 2.3.10, Arduino-ESP32 3.3.11 |
| Libraries | LVGL 8.4, Arduino_GFX_Library, TAMC_GT911 |
| USB | USB-OTG (TinyUSB); USB CDC On Boot Disabled; DFU / MSC Disabled |

The supplied pin header documents the display/touch wiring and the enabled GPIO5 display-reset modification. Use the provided `lv_conf.h` as required by your LVGL installation. Retain the board-specific flash size, partition scheme and upload settings. Keep the sketch folder and INO filename matching. Native USB uses GPIO19 D− and GPIO20 D+. If the upload port is absent, enter the ROM bootloader with BOOT/RESET.

### SD card

**Back up the SD card first.** Extract the separate V1.0.0 FINAL Factory Library and copy its `RTAL_DRUMTRONIQUE` folder to the SD root without overwriting personal data.

```text
SD root/
└── RTAL_DRUMTRONIQUE/
    ├── KITS/       K000.rtd … K127.rtd
    ├── PATTERNS/   P000.rtp … P127.rtp
    └── SONGS/      S000.rts … S015.rts (factory)
```

CLASSIC, TIGHT and INDUSTR are stored internally with ten patches each and master 127, identical to Factory Library K000–K002. Without SD or when files are missing, these slots can be loaded in the KIT Manager or via MIDI PC (bank 0). Valid SD files/backups take priority; existing invalid files remain load errors. Saving and songs with SD references require an SD card.

The compact Factory Library includes 128 kits, 128 patterns and 16 songs. Pattern saving automatically selects the smallest lossless V1/V2/V3 format. Songs reference patterns and kits rather than embedding copies. Pattern and song writes verify temporary files and attempt rollback on errors; this is not a guarantee of power-loss atomicity on FAT. Keep regular backups and never remove the card during SAVE.

Compile and upload the complete firmware source. Verify MIDI reception, audio output and access to kits, patterns and songs after reboot. No compiled firmware binary is supplied here.

## MIDI and interoperability

DIN MIDI and USB MIDI Device share the same engine. Send notes 53–62 to trigger the ten drums; CC14 selects the edit drum; CC7 controls master level; CC32 selects kit (0), pattern (1) or song (2) bank and Program Change selects a slot. The 24 sound parameters are assignable through MIDI Learn. USB MIDI and DIN MIDI support clock and transport; use a single clock master. In INT, CLOCK OUT sends clock and start/stop over both interfaces. EXT does not echo incoming clock. USB MIDI Host, USB audio, MIDI Thru, sequencer note transmission, CC feedback and SysEx are not included in V1.0.0.

See the [MIDI implementation](MIDI_IMPLEMENTATION.md) for complete factory mappings and performance CCs.

## Release scope and attribution

RealTimeAudioLab implemented the ESP32-S3 port, ten-channel integration, touch sound editor, SD kit/pattern/song storage, dual-core audio integration, advanced sequencer, per-step multi-parameter locks, automation recording, live performance tools, song arranger, MIDI Learn, DIN/USB MIDI integration and diagnostics. The original drum-synthesis foundation is the work of Federico Ciapi. This release retains original copyright and licensing notices; see [LICENSE](LICENSE), [CREDITS.md](CREDITS.md) and [ORIGINAL_LICENSING.md](ORIGINAL_LICENSING.md).

**Developed and extended by [RealTimeAudioLab](https://github.com/RealTimeAudioLab).**

**With sincere thanks to [Federico Ciapi (fc79)](https://github.com/fc79) for [the original drumtonic project](https://github.com/fc79/drumtonic).**

[Sound Matcher RTD compatibility patch](tools/DRUMTRONIQUE_Sound_Matcher_RTD_Compatibility.zip) — required for FINAL-compatible kit import/export from the unpatched RC3/RC6 tool.
