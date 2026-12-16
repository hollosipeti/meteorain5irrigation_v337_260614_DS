# MeteoRain 5

**ESP32-based five-zone smart irrigation controller with weather-adaptive watering and local scheduling.**

[Magyar dokumentáció](README.hu.md) · [User guide (EN)](docs/user-guide.en.md) · [Használati útmutató (HU)](docs/user-guide.hu.md)

![MeteoRain 5 functional architecture](docs/assets/architecture.svg)

MeteoRain 5 combines a custom five-relay controller, Espressif ESP RainMaker remote control, Open-Meteo weather forecasts and a battery-backed DS3231 real-time clock. It is designed to continue its main irrigation schedule even when Internet access is unavailable.

## Features

| Feature | Description |
| --- | --- |
| Five irrigation zones | Individual relay control and selectable participation in automatic cycles |
| Sequential watering | Enabled zones run in order; a 3-second switching interval is documented |
| Zone duration | 1–60 minutes per zone |
| Seasonal adjustment | Global 10–180% duration scaling |
| Weather Auto-Scale | Forecast-based adjustment using reference evapotranspiration (ET₀) and expected rainfall |
| Local main schedule | Configurable start hour, minute and recurrence |
| Additional schedules | ESP RainMaker scheduling |
| Offline timekeeping | DS3231 RTC and NTP synchronization |
| Safe Boot | Outputs are intended to start switched off |
| Persistent settings | Local storage of zone and main schedule settings |
| Diagnostics | Clock, last boot, Wi-Fi RSSI, supply voltage and last-run information |

## Getting started

1. Read the [hardware notes](docs/hardware.md) before connecting valves or power.
2. Install the ESP RainMaker mobile app and sign in.
3. Provision the programmed controller via Bluetooth using its own QR code.
4. Set the base watering duration and enable the desired zones.
5. Set the main schedule and test a supervised cycle before enabling unattended operation.
6. Optionally enable Weather Auto-Scale after calibrating watering times at 100%.

## Documentation

- [English user guide](docs/user-guide.en.md)
- [Magyar használati útmutató](docs/user-guide.hu.md)
- [Hardware overview](docs/hardware.md)
- [Firmware and build information](firmware/README.md)
- [Documentation reconciliation / version notes](docs/version-notes.md)

## Project status

The repository name refers to the intended V3.3.7 / 260614 DS revision. The original README describes an optimized, array-based V3 with Weather Auto-Scale. The firmware source, exact build environment and hardware design files are not yet present. The behavior described here is based on the supplied user manuals, not a verified firmware build. No binary or hardware test result is claimed.

## Technologies

[ESP RainMaker](https://rainmaker.espressif.com/) · [Open-Meteo](https://open-meteo.com/) · ESP32 · DS3231 RTC

## License

[MIT](LICENSE) © 2026 hollosipeti.
