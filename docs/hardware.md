# Hardware / Hardver

[Home](../README.md)

The supplied manual shows a custom five-channel PCB with an ESP32 development board, DS3231 RTC module and five relay outputs.

| Component | Documented information |
| --- | --- |
| Microcontroller | ESP32 |
| RTC | DS3231, coin-cell backed |
| Outputs | Five relay channels |
| Supply | PCB marking shows 24 V input; internal rail described as approximately 5 V |
| User controls | BOOT and EN buttons |
| Status | Wi-Fi LED and relay indicators |

![Functional block diagram](assets/architecture.svg)

This is a functional overview, **not a wiring diagram**. AC/DC input type, allowable voltage range, valve wiring, relay contact ratings, protection devices, GPIO assignments and the power measurement circuit must be verified against the actual schematic and firmware before installation. Do not infer the supply type from the 24 V marking alone.

Use compatible valves and a correctly rated isolated power supply and protection. Disconnect power before wiring, and verify safe boot and output switching with suitable test loads before connecting irrigation valves. The firmware's reported output state is not independent proof of relay contact or valve position.

## Pending hardware files

- Original PCB photos and application screenshots (review for credentials and location before publication).
- Schematic, PCB layout and bill of materials, if available.
- Verified wiring, GPIO map and supply specifications.
