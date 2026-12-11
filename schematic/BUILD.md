# Build / Kompilierung – DRUMTRONIQUE V1.0.2 FINAL

| Setting | Documented configuration |
|---|---|
| Arduino IDE | 2.3.10 |
| Arduino-ESP32 | 3.3.11 |
| Board | JC4827W543, ESP32-S3, 240 MHz |
| PSRAM | OPI, 8 MB on tested board |
| LVGL | 8.4 with supplied lv_conf.h |
| Libraries | Arduino_GFX_Library, TAMC_GT911 (exact versions not recorded) |
| USB mode | USB-OTG (TinyUSB) |
| CDC / DFU / MSC on boot | Disabled |
| Flash size, partition, FQBN, upload speed | Retain previously successful board settings; exact values not recorded |

DE: Firmwarearchiv entpacken, gleichnamigen Sketch-Ordner und INO gemeinsam belassen. Bibliotheken installieren, lv_conf.h korrekt einbinden, USB- und PSRAM-Einstellungen wie oben setzen. SD sichern. Kompilieren und auf das Board laden; bei fehlendem Port BOOT/RESET verwenden. Vollständige erfolgreiche Compiler-Ausgabe mit Board-FQBN, Flash/Partition und Bibliotheksversionen für reproduzierbaren Build archivieren.

EN: Extract the firmware archive, keep sketch directory and INO names identical. Install libraries and configure lv_conf.h. Preserve the proven board-specific settings; compile/upload and verify boot, MIDI and audio. Save verbose compiler output with FQBN, library versions and partition/flash settings. No independently compiled FINAL binary is supplied.

## Pin reference (from PINS_JC4827W543.h and sketch README)

| Interface | GPIO |
|---|---|
| I2S output | BCLK 16, LRCK 15, DOUT 7 |
| DIN MIDI | RX 17, TX 18 |
| Native USB | D− 19, D+ 20 |
| NV3041A QSPI | CS 45, SCK 47, D0 21, D1 48, D2 40, D3 39, BL 1; 32 MHz |
| Display reset | GPIO5 through 220 Ω, 50 ms low / 150 ms release |
| GT911 | SDA 8, SCL 4, INT 3, RES 38 |
| SD SPI | SCK 12, MISO 13, MOSI 11, CS 10; 8 MHz |

See [hardware notes](../schematic/HARDWARE.md). No ADC/audio input, USB audio or USB Host in this firmware.

## Host tests
From repository root or extracted full FINAL archive: `sh tests/run_host.sh` under Linux/WSL (POSIX shell, C++ compiler, Python 3). Host mocks do not replace target build or hardware validation.
