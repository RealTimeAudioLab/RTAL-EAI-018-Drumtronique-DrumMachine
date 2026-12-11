# DRUMTRONIQUE hardware / Hardware-Unterlagen

- [JC4827W543 modification DE](RTAL_JC4827W543_HARDWARE_MODIFICATION_DE.pdf)
- [JC4827W543 modification EN](RTAL_JC4827W543_HARDWARE_MODIFICATION_EN.pdf)
- [Existing schematic – reference only](RTAL_DRUMTRONIQUE_Hardware_Schematic_REFERENCE.pdf)

**DE:** Der Schaltplan ist die bisherige Hardware-Referenz mit korrigierten PDF-Metadaten, keine neue validierte Schaltung. PCM1808 ist im Referenzplan optional dargestellt, wird von DRUMTRONIQUE nicht genutzt. Die 3,3-V-Versorgung des 6N138 im Altplan liegt außerhalb der empfohlenen 4,5-V-Mindestversorgung gemäß dem im Audit verwendeten [Broadcom-Datenblatt](https://docs.broadcom.com/doc/AV02-1359EN). MIDI-Eingang vor Nachbau elektrisch prüfen; niemals 5 V an ESP32-S3-GPIO. Keine ungetestete Schaltungsänderung übernehmen. Der aktivierte GPIO5-Display-Reset (220 Ω zum Reset-Knoten; bestehende 10 kΩ/1 µF beibehalten) ist im Pin-Header dokumentiert. Boardrevision vor Modifikation prüfen.

**EN:** Existing reference schematic with corrected metadata, not a redesigned/validated circuit. PCM1808 is optional in the reference and unused by the firmware. The depicted 3.3 V 6N138 supply is below the recommended 4.5 V minimum in the datasheet referenced in the audit. Verify the MIDI input electrically before replication; never apply 5 V to an ESP32-S3 GPIO. No untested circuit change is proposed. Enabled GPIO5 display reset uses 220 Ω to the reset node; keep existing 10 kΩ/1 µF; check board revision first.

[Build and wiring](../schematic/BUILD.md)
