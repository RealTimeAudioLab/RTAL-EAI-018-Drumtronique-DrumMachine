# Credits & Acknowledgements / Danksagung

## Federico Ciapi (fc79) — original drum synthesis

**Original project:** [drumtonic](https://github.com/fc79/drumtonic)  
**Author:** [Federico Ciapi (fc79)](https://github.com/fc79)

**DE:** Ein besonderer und ausdrücklicher Dank gilt Federico Ciapi. Seine hochwertige, kompakte Drum-Synthese und die Veröffentlichung des Quellcodes unter der GPL bilden die klangliche Grundlage von DRUMTRONIQUE. Ohne seine Arbeit wäre dieses Projekt in dieser Form nicht entstanden. Die ursprüngliche DSP-Engine, zugehörigen Tabellen und die ursprünglichen Factory-Kit-Daten werden als solche gewürdigt; ihre Herkunft und Lizenz bleiben erhalten.

**EN:** Our sincere thanks and appreciation go to Federico Ciapi. His carefully crafted drum synthesis and decision to share its source under the GPL form the sonic foundation of DRUMTRONIQUE. This project would not exist in its present form without his work. We acknowledge the original DSP engine, associated tables and factory kit data and retain their provenance and licensing.

## RealTimeAudioLab — ESP32-S3 port and extensions

[RealTimeAudioLab](https://github.com/RealTimeAudioLab)

DE: Portierung und Integration für ESP32-S3, zehn Drum-Kanäle, Touch-GUI, SD-Kit-/Pattern-/Song-Verwaltung, erweiterter Sequencer, Multi-Parameter-Locks, Recording, Live-Performance, DIN/USB-MIDI, Bedienungshilfen und Systemdiagnose. DRUMTRONIQUE ist eine eigenständige Weiterentwicklung, nicht das Originalprojekt.

EN: ESP32-S3 adaptation and integration, ten drum channels, touchscreen GUI, SD kit/pattern/song storage, extended sequencer, multiple parameter locks, recording, live performance, DIN/USB MIDI, contextual help and system monitoring. DRUMTRONIQUE is an independent derivative project, not the original project.

## Design provenance / Technische Herkunft

The original DSP baseline is fc79/drumtonic (commit `faff70b6ddb8e93e6ae6aa6a38990541264f1ca1`, as identified in the V1.0.0 release audit). The sequencer uses concepts from RealTimeAudioLab MiniAmused (24 PPQN, swing, snapshot/record cursor) and Phoenix (audio-owned event scheduling); the external BPM estimator is adapted from PhoenixOS. These are provenance references, not product branding.

## Licensing / Lizenz

GPL-3.0-only. See [LICENSE](LICENSE). Original licensing and attribution notices are retained verbatim in [ORIGINAL_LICENSING.md](ORIGINAL_LICENSING.md), including upstream projects and third-party names; the list describes the upstream tree, not necessarily components shipped in this port. Original names in those notices are not DRUMTRONIQUE branding. Upstream logos are not included. No endorsement by the upstream author or other named parties is implied. If distributing firmware binaries, comply with GPLv3 corresponding-source obligations.


## Companion Sound Matcher
The offline renderer uses the original synthesis by Federico Ciapi (fc79), with matching and Windows tools developed by RealTimeAudioLab. See SOUND_MATCHER.md in the project documentation.
