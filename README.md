# RealTimeAudioLab DRUMTRONIQUE

**Real-time drum synthesis · Advanced sequencing · Live performance**

**V1.0.2 FINAL · 2 December 2026 · Documentation REV5**

![DRUMTRONIQUE enclosure visualization and MAIN sound editor](assets/gui/device-front.jpg)

DRUMTRONIQUE is an independent, standalone ten-channel drum synthesizer and performance sequencer for the ESP32-S3. Its sounds are generated in real time by the synthesis engine, rather than played back from sample libraries. It combines a dedicated touch interface with advanced sequencing, song arrangement, parameter automation and DIN / USB MIDI.

**Original synthesis engine:** [Federico Ciapi (fc79)](https://github.com/fc79), [drumtonic](https://github.com/fc79/drumtonic). Our sincere thanks and appreciation go to Federico for his excellent engine and for making its source available under the GPL. His work is the sonic foundation of this instrument. **Port and extensions:** [RealTimeAudioLab](https://github.com/RealTimeAudioLab). See [Credits](CREDITS.md) and [original licensing notices](ORIGINAL_LICENSING.md).

## Downloads

| Package | Download |
|---|---|
| ESP32-S3 firmware source | [V1.0.2 release asset](https://github.com/RealTimeAudioLab/RTAL-EAI-018-Drumtronique-DrumMachine/releases/download/V1.0.2/RTAL_DRUMTRONIQUE_V1_0_2_FINAL.ZIP) · [repository sketch](firmware/RTAL_DRUMTRONIQUE_V1_0_2_FINAL/) |
| Factory Library | [SD ZIP](sd_card_content/RTAL_DRUMTRONIQUE_V1_0_0_FACTORY_LIBRARY_FINAL.zip) · [installation](sd_card_content/README.md) |
| Sound Matcher Professional for Windows | [RC7 FIX1 Windows ZIP](https://github.com/RealTimeAudioLab/RTAL-EAI-018-Drumtronique-DrumMachine/releases/download/sound-matcher-v1.0.0-rc7-fix1/DRUMTRONIQUE_Sound_Matcher.ZIP) · [pre-release notes](https://github.com/RealTimeAudioLab/RTAL-EAI-018-Drumtronique-DrumMachine/releases/tag/sound-matcher-v1.0.0-rc7-fix1) |
| Manuals and DSP analysis | [Documentation index](docs/README.md) |
| MIDI reference | [MIDI index](midi/README.md) |

## Quick start

1. Download the [firmware and Factory Library](https://github.com/RealTimeAudioLab/RTAL-EAI-018-Drumtronique-DrumMachine/releases).
2. Follow [BUILD.md](schematic/BUILD.md) and [hardware notes](schematic/HARDWARE.md). Back up SD; no data migration required.
3. Compile the matching sketch folder and INO, upload, verify MIDI and audio.
4. For PC sound design, download the **complete RC7 FIX1 Windows ZIP** from [Releases](https://github.com/RealTimeAudioLab/RTAL-EAI-018-Drumtronique-DrumMachine/releases), extract and start the EXE next to `_internal`.

## V1.0.2 – Pattern & Song Browse Auto-Repeat

Tap either slot arrow for one step; hold it for automatic increment/decrement. Release stops without another step. P000–P127 and S000–S127 wrap cyclically. Only the selection and name preview change; the loaded pattern/song and playback stay unchanged until an explicit confirmed action. A new selection cancels an armed confirmation. Repeat timing matches the KIT Manager.

RC1 was confirmed operational on 2 December 2026. FINAL changes only identification. See [validation](VALIDATION.md) for the limits of testing.

## V1.0.1 – Release Quality & Reliability (retained)

- **Kit validation:** All 240 sound values and master must be 0–127. CRC-valid out-of-range data is rejected.
- **Safe storage:** Write, re-read and compare temporary payload. Rotate a valid primary to .bak; never replace a good backup with a corrupt primary. Verified .tmp can remain for manual recovery. No power-loss/FAT guarantee.
- **Dual-core transfer:** Single-flight mailbox, 32-bit token (30-bit ID, 2-bit phase), atomic claim/cancel and release/acquire. 150 ms timeout before claim; control waits after claim. Audio never waits on GUI/SD. 512 bytes additional queue payload. Stalled audio may still block control.
- **Recall and diagnostics:** Internal K000–K002 slots persist with RECALL ON; valid SD files take priority. USB TX counts failed writes on an active USB connection since RESET MAX. Historical monitor image shows earlier layout.
- **Validation:** V1.0.1 RC1 was confirmed operational on 1 Dec 2026; the changes are retained in V1.0.2. DSP and factory data unchanged.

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

- [Build](schematic/BUILD.md)
- [MIDI chart PDF](midi/DRUMTRONIQUE_MIDI_Implementation_Chart.pdf) · [XLSX](midi/DRUMTRONIQUE_MIDI_Implementation_Chart.xlsx)
- [Hardware schematic and modification](schematic/HARDWARE.md)

- [Sound Matcher Manual (DE, PDF)](sound_matcher/DRUMTRONIQUE_Sound_Matcher_Manual_DE.pdf)
- [Sound Matcher Manual (EN, PDF)](sound_matcher/DRUMTRONIQUE_Sound_Matcher_Manual_EN.pdf)
- [Sound Matcher guide / overview](sound_matcher/README.md)

- [Bedienungshandbuch (DE, PDF)](docs/DRUMTRONIQUE_V1_0_2_Manual_DE.pdf)
- [User Manual (EN, PDF)](docs/DRUMTRONIQUE_V1_0_2_Manual_EN.pdf)
- [DSP Architecture & Performance Analysis (DE, PDF)](docs/DRUMTRONIQUE_V1_0_2_DSP_Architecture_Performance_DE.pdf)
- [DSP Architecture & Performance Analysis (EN, PDF)](docs/DRUMTRONIQUE_V1_0_2_DSP_Architecture_Performance_EN.pdf)
- [MIDI implementation](midi/MIDI_IMPLEMENTATION.md)
- [Credits](CREDITS.md) · [GPL license](LICENSE)

- [Changelog](CHANGELOG.md) · [File formats](FILE_FORMATS.md) · [Validation](VALIDATION.md) · [Image provenance](PHOTO_SOURCES.md) · [Host tests](tests/README.md)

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

Browse by name, tap or hold the slot arrows for auto-repeat, load, save, rename and prepare live pattern changes.

![Pattern manager](assets/gui/pattern-manager.jpg)

### Song arranger

Build arrangements of up to 16 positions. Tap or hold the slot arrows to browse song names before loading; the active song remains separate.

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

Inspect DSP and work timing, free memory, XRUN and drop counters. The historical image reflects an earlier measurement window, not a maximum-load guarantee. V1.0.1 additionally displays USB TX failures.

![System monitor](assets/gui/system-monitor.jpg)

## Companion Windows application: SOUND MATCHER PROFESSIONAL

DRUMTRONIQUE SOUND MATCHER PROFESSIONAL is a separate Windows tool for synthesizing drum patches from WAV references. Published RC7 FIX1 (launcher/studio, prior binary audit); Kit Builder and Batch still show RC3. Screenshots are historical RC3. Download the complete Windows ZIP from GitHub Releases.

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

**Compatibility:** RC7 FIX1 writes RDTK according to the binary audit; the older patch is not required for this version. Clean-PC and target roundtrip tests remain open. Use existing RTD / Import RTD with a copy of a FINAL kit to preserve other channels and master. Verify batch assignments and internal templates.

**Research:** RC6 RESEARCH implemented B0_ORIGINAL as a standalone native C renderer: two soft-clipped square oscillators, weighted mix, one-pole low-pass and exponential decay. Prior binary audit indicates RC7 FIX1 integrates Dual Square optimization and JSON saving in Studio. No FINAL RTD export or ESP32 Dual Square synthesis.

See [Sound Matcher guide](sound_matcher/README.md) and the bilingual manuals for installation, workflows and exact algorithm details. The Windows tool is separate from the FINAL firmware release.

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

**Back up the SD card first.** Extract the unchanged Factory Library (compatible with V1.0.0–V1.0.2) and copy its `RTAL_DRUMTRONIQUE` folder to the SD root without overwriting personal data.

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

DIN MIDI and USB MIDI Device share the same engine. Send notes 53–62 to trigger the ten drums; CC14 selects the edit drum; CC7 controls master level; CC32 selects kit (0), pattern (1) or song (2) bank and Program Change selects a slot. The 24 sound parameters are assignable through MIDI Learn. USB MIDI and DIN MIDI support clock and transport; use a single clock master. In INT, CLOCK OUT sends clock and start/stop over both interfaces. EXT does not echo incoming clock. USB MIDI Host, USB audio, MIDI Thru, sequencer note transmission, CC feedback and SysEx are not included in V1.0.2.

See the [MIDI implementation](midi/MIDI_IMPLEMENTATION.md) for complete factory mappings and performance CCs.

## Release scope and attribution

RealTimeAudioLab implemented the ESP32-S3 port, ten-channel integration, touch sound editor, SD kit/pattern/song storage, dual-core audio integration, advanced sequencer, per-step multi-parameter locks, automation recording, live performance tools, song arranger, MIDI Learn, DIN/USB MIDI integration and diagnostics. The original drum-synthesis foundation is the work of Federico Ciapi. This release retains original copyright and licensing notices; see [LICENSE](LICENSE), [CREDITS.md](CREDITS.md) and [ORIGINAL_LICENSING.md](ORIGINAL_LICENSING.md).

**Developed and extended by [RealTimeAudioLab](https://github.com/RealTimeAudioLab).**

**With sincere thanks to [Federico Ciapi (fc79)](https://github.com/fc79) for [the original drumtonic project](https://github.com/fc79/drumtonic).**

[Download the complete Sound Matcher Windows ZIP via Releases](https://github.com/RealTimeAudioLab/RTAL-EAI-018-Drumtronique-DrumMachine/releases).
