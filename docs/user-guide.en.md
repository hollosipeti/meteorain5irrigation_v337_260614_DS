# MeteoRain 5 – user guide

[Home](../README.md) · [Magyar](user-guide.hu.md)

This guide follows the supplied DOCX manual; see [version notes](version-notes.md) for conflicting details in the PDF. Firmware behavior has not yet been verified.

## Setup

Install the ESP RainMaker mobile app and sign in. On first boot or after an appropriate reset, provision the programmed controller using Add Device and its own BLE provisioning QR code. Enter its proof-of-possession code if prompted, select Wi-Fi and provide the network password. A steady Wi-Fi LED is described as the connection indicator. Keep active provisioning codes and installation coordinates out of public documentation.

## App controls

| Panel | Purpose |
| --- | --- |
| Program | Start/stop the sequence, seasonal adjustment and local main schedule |
| Zones 1–5 | Manual control, base duration, Auto Program participation, last run |
| Weather Auto-Scale | Forecast-based adjustment and weather information |
| System | Clock, last boot, RSSI and supply voltage |

## Watering

Set each zone's base duration (1–60 minutes) and enable Auto Program for the zones to include. Start the sequence with Program Power. The controller is documented to turn off active zones, wait three seconds and run enabled zones in order. Season Shift scales automatic duration globally from 10% to 180%; 100% is the base setting. For example, 20 minutes at 150% gives 30 minutes.

Starting a zone manually during an automatic cycle cancels the cycle. The DOCX says manual watering stops after its configured duration, whereas the PDF says it does not. Until confirmed against the source, supervise manual watering and stop it explicitly when needed. Last-run timestamps do not prove water flow.

## Main schedule and additional schedules

Enable the local main schedule and set its hour, minute and recurrence (1 = every day, 2 = every other day, etc.). According to the DOCX, it operates without Internet when power and valid RTC time are available.

For extra RainMaker schedules:

1. Open Schedules, press +, enter a name and confirm.
2. Set Time and optionally select Repeat weekdays; without repeat it is a one-time event.
3. Select Program Power ON or a desired zone action.
4. Select only other parameters you intend to change.
5. Press DONE, then SAVE.

Zone duration and Auto Program may also be scheduled. Avoid overlapping schedules until conflict handling has been verified.

## Weather Auto-Scale

The documented feature uses Open-Meteo forecasts, reference evapotranspiration (ET₀) and predicted rainfall. ET₀ estimates reference-surface water loss; it is not a direct soil moisture measurement. Disable Auto-Scale, set Season Shift to 100%, tune the base durations for a typical warm summer day, then enable Auto-Scale.

Hot, windy conditions can increase watering; cool or rainy forecasts can decrease it. The manuals describe a minimum of 10% for forecast rainfall above 6 mm, not a complete rain shutoff. Manually changing Season Shift disables automatic adjustment. A prolonged weather data failure triggers a 100% fallback, followed by automatic recovery. The precise timeout and reference ET₀ differ between manuals.

## Power and connectivity failures

| Condition | Documented behavior |
| --- | --- |
| Power failure | No powered operation |
| Restart | Outputs start off and saved settings are restored |
| Network loss after initialization | Previously initialized RainMaker schedules may continue locally |
| Cold boot without a network | Local main schedule uses the RTC; additional RainMaker schedules are not assured |
| Reconnection | Status, last-run information and weather tracking are restored |

DS3231 timekeeping supports offline operation; NTP provides online synchronization. The DOCX describes a periodic two-minute UI state report while connected. This does not constitute independent valve position or flow feedback.

## Diagnostics

The System panel displays controller time, last boot, Wi-Fi RSSI and internal supply voltage (about 5 V according to the manual). More negative RSSI usually indicates weaker reception. Verify abnormal voltage with a meter.

## Sharing and removal

A second user installs RainMaker and creates their own account. On the primary account, open device information (ⓘ), select Shared with → Add Member, enter their account email and press ADD. The invited user accepts in Settings. Shared users can control the device and may change schedules.

To remove the controller from an account, use device information → REMOVE, then factory reset the device if provisioning it again.

## Reset and restart

| Button | Duration | Function |
| --- | --- | --- |
| BOOT | 3–10 seconds | Wi-Fi reset; account association retained according to the manual |
| BOOT | More than 10 seconds | Factory reset; settings and registration cleared |
| EN | Short press | Restart with saved settings retained |

For Wi-Fi changes, keep the device in the app. Factory reset may require removing and provisioning it again.

## Troubleshooting

If the app displays an incorrect state, check connectivity and the actual controller output. If a scheduled cycle does not start, check time, schedule enablement, zone selection and start time. If weather scaling is wrong, check location configuration, forecast data and Auto-Scale status. Test all output and outage behavior under supervision before unattended use.

See [hardware notes](hardware.md) for installation limitations.
