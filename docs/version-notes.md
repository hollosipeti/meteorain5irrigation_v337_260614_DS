# Documentation and version notes

[Home](../README.md)

The repository name suggests V3.3.7 / 260614 DS. No firmware source is currently available to confirm the version string or behavior.

Two author-supplied manuals describe materially different behavior. The DOCX appears to represent the later design and is used as the provisional documentation baseline. Its chronology and applicability to V3.3.7 must be confirmed by the author or source code.

| Item | PDF manual | DOCX manual |
| --- | --- | --- |
| Main schedule | Separate offline emergency schedule after a networkless boot | Independently enabled local main schedule, also available offline |
| Manual zone start | No automatic shutoff | Stops after configured duration |
| Weather fallback timeout | 1 hour | 2 hours |
| ET₀ at 100% | Approx. 4.5 mm | Approx. 5 mm |

The manuals state 10–180% seasonal adjustment, but a screenshot in the PDF shows a lower slider endpoint of 20%. Check the source and current UI. Exact scaling formula, rounding, missed-run behavior, collision handling and persistence implementation also require verification.

## Release acceptance checklist

- [ ] Confirm source version and Arduino/ESP32 toolchain.
- [ ] Confirm GPIO assignments, board and relay output polarity.
- [ ] Verify manual zone timeout and automatic program interruption.
- [ ] Verify sequence timing and safe boot with test loads.
- [ ] Verify local schedule, recurrence and behavior when powered on offline.
- [ ] Verify RainMaker additional schedules and reconnection behavior.
- [ ] Verify ET₀ calculation, rainfall thresholds, scaling bounds and fallback timeout.
- [ ] Verify persistence, reset behavior and UI synchronization.
- [ ] Remove device-specific credentials, coordinates and private data before publishing.
- [ ] Publish verified build instructions and a version-matched user manual.

No item above is represented as tested by this documentation commit.
