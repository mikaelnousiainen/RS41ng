# Native RS41 mode

The native RS41 mode makes a reprogrammed RS41 transmit **genuine Vaisala RS41 telemetry frames**
(4800 baud 2-FSK, the same frame format as a flying radiosonde) on a frequency of your choice in
the 70 cm band. Unmodified radiosonde receivers decode the tracker as an ordinary RS41 and show its
ID, position, altitude and speed:

* [MySondyGo](https://www.mysondy.com/) (TTGO firmware + Android app)
* [rdzTTGOsonde](https://github.com/dl9rdz/rdz_ttgo_sonde)
* [radiosonde_auto_rx](https://github.com/projecthorus/radiosonde_auto_rx) and
  [rs1729 rs41mod](https://github.com/rs1729/RS)

This is useful when you already own such a receiver, for example to track model rockets or
balloons, or for radio direction-finding exercises.

> **Do not let your tracker show up as a radiosonde on public maps.** Disable uploads to SondeHub,
> radiosondy.info and APRS in every receiver that listens to the tracker (MySondyGo app settings,
> rdzTTGOsonde feeds, `sondehub_enabled = False` in auto_rx). Do not use IDs that look like real
> Vaisala serial numbers.

## Band profiles

The meteorological band 400-406 MHz is **never** allowed: the build fails if the RS41 mode
frequency is inside it. Two band profiles set the remaining rules, enforced at build time and in the
web configurator:

| | `RS41_BAND_ISM` (default) | `RS41_BAND_HAM` |
|---|---|---|
| Who | Anyone (license-free) | Licensed radio amateurs |
| Frequency | 434.0525-434.7775 MHz | 430-440 MHz, not 435-438 MHz (satellites); warning outside 432.5-435 MHz |
| Max TX power step | 3 (about +8 dBm) | 7 (about +20 dBm) |
| ID | Free text | Your call sign |

The ISM window is the 434.040-434.790 MHz sub-band of ERC Recommendation 70-03 Annex 1 (non-specific
short range devices), which allows 10 mW ERP and a 100 % duty cycle for a bandwidth up to 25 kHz.
The rest of the 433 MHz ISM band is limited to a 10 % duty cycle, which a 1 Hz RS41 tracker (60 %
duty cycle) exceeds. **Check your national regulations**; they may differ.

The default frequency is 434.475 MHz. Avoid 433.800 MHz (APRS in IARU Region 1) and frequencies
used locally by other trackers.

## Configuration

| Setting | Default | Meaning |
|---|---|---|
| `RADIO_TX_RS41` | `false` | Enable the mode (in the round-robin with other enabled modes) |
| `RADIO_TX_RS41_COUNT` | `1` | Frames per round-robin turn |
| `RADIO_TX_RS41_CONTINUOUS` | `false` | Send only RS41 frames, one per `RS41_FRAME_INTERVAL_MS`. Recommended for trackers |
| `RADIO_TX_FREQUENCY_RS41` | `434475000` | Frequency in Hz |
| `RS41_BAND_PROFILE` | `RS41_BAND_ISM` | `RS41_BAND_ISM` or `RS41_BAND_HAM` |
| `RS41_ID` | `"ROCKET01"` | 1-8 characters `A-Z`, `0-9`, `-`; shown as the sonde serial. HAM: use `CALLSIGN` |
| `RS41_CW_ID_INTERVAL_SECONDS` | `600` | HAM profile: CW identification `DE <CALLSIGN>` at start-up and then every N seconds (60-1800); it replaces one frame |
| `RS41_ID_PADDING` | `' '` | Padding for IDs shorter than 8 characters |
| `RS41_TX_POWER` | `3` | Si4032 power step 0-7 |
| `RS41_FRAME_INTERVAL_MS` | `1000` | 1000-10000 ms. One frame takes 600 ms on air |

Example `config.yaml` for a license-free tracker:

```yaml
hardware:
  type: RS41
tx_modes:
  radio_tx_horus_v3: false
  radio_tx_rs41: true
  radio_tx_rs41_continuous: true
  radio_tx_frequency_rs41: 434475000
rs41:
  band_profile: RS41_BAND_ISM
  id: ROCKET01
  tx_power: 3
```

The firmware refuses to transmit RS41 frames (error code 42) if the ID is invalid, or, with the
HAM profile, if the ID or `CALLSIGN` is still the RS41ng placeholder call sign `4FSKTEST`.

## Receiver setup

* Tune the receiver to the tracker frequency and select sonde type **RS41**.
* auto_rx: set `min_freq` / `max_freq` around the tracker frequency. If the scanner does not
  detect a strong tracker, try a fixed `gain` instead of `-1` (automatic gain).
* Disable all uploads (see the warning above).
* The tracker frequency is not stored in the frame: the RS41 calibration data can only describe
  400-410 MHz, so that field is sent as zero. Receivers show their own tuned frequency.

## What is in the frame

| Block | Content |
|---|---|
| STATUS | Frame counter, ID, battery voltage, flight status, TX power step, one of 51 configuration subframes |
| MEAS | Zero: no sensor boom measurements. Receivers show no or invalid temperature / humidity |
| GPSINFO | GPS week and time of week |
| GPSRAW | Zero (no raw GPS measurements) |
| GPSPOS | ECEF position and velocity computed from the GPS fix, satellite count, pDOP |

Without a GPS fix, the last valid position is repeated with the current satellite count, so
receivers keep showing the last known position. Before the first fix the position is zero and
the satellite count is sent as 0, so receivers do not show the tracker at 0° N 0° E.

The configuration subframes are synthetic: they carry the sonde type "RS41-SG", a disabled kill
timer and burst kill, and zeros for the sensor calibration. They contain no factory calibration data.

## Model rocket preset

A rocket flies for a few minutes, may land out of sight and should stay findable for days. This
configuration combines the native RS41 mode with the landed mode options:

```yaml
gps:
  dynamic_model: 8                    # airborne <4g, the highest u-blox model; boost above 4 g may still drop the fix
landed:
  enable: true
  arm_relative_meters: 50             # armed once 50 m above the launch site
  detect_method: LANDED_MODE_DETECT_ALTITUDE_STABLE   # altitude within +/- 10 m for 120 s
  apogee_timeout_minutes: 10          # fallback, e.g. no GPS fix after landing
  gps_fix_timeout_seconds: 15
  stage1_interval_seconds: 1          # every second for 1 hour
  stage1_duration_seconds: 3600
  stage2_interval_seconds: 5          # every 5 s for 1 hour
  stage2_duration_seconds: 3600
  stage3_interval_seconds: 10         # every 10 s for 4 hours
  stage3_duration_seconds: 14400
  stage4_interval_seconds: 60         # then every minute, GPS asleep in between
  transmit_count: 3                   # 3 frames per transmission, in every stage (stage 1 at 1 s is continuous)
  tx_cached_on_no_fix: true           # send the landing position when the GPS has no fix
  pip_enable: false                   # the PIP beacon uses its own frequency (default 432.501 MHz, not license-free)
```

With the ISM profile the build fails if landed mode would send PIP beacons outside the ISM window.

MySondyGo keeps showing the last position between frames (marked as stale), so the long
intervals of the last stages work with it.

## How the frame is transmitted

The Si4032 sends the frame in **direct asynchronous FSK mode**: the firmware programs the
frequency and deviation, switches the transmitter on and a 4800 Hz timer interrupt puts each bit
of the 360-byte on-air frame (40 bytes preamble + 320 bytes frame) on the Si4032 SDI pin. The
timer runs at exactly 4800 Bd (5000 ticks of the 24 MHz timer clock).

The Si4032 FIFO mode is not usable for RS41 frames: its packet length register is 8 bits, so the
transmission stops after `360 & 0xFF` = 104 bytes.

Verified on an RSM425 board (STM32L412, `RS41_RSM4x4` build): complete 600 ms frames, all block
CRCs correct in an SDR capture, decoded by MySondyGo with position.

## Testing

* `tests/rs41_frame_test.c` (run with `ctest`) checks the CRC, the Reed-Solomon parity (by syndrome
  computation), the whitening, the block layout and the ECEF conversion.
* `rs41_frame_test --dump FILE N` writes N consecutive frames, which can be modulated to audio and
  decoded with rs41mod as an end-to-end check.
