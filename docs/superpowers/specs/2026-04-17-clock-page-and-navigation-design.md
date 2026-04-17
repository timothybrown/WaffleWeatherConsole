# Clock Page & Navigation Framework Design

> Date: 2026-04-17

## Overview

Add a multi-page navigation framework and a new "clock page" to the ePaper console. The clock page is inspired by the La Crosse atomic clock aesthetic: large time display dominating the top half, indoor/forecast/outdoor info strip across the bottom. The navigation framework supports page switching via Left/Right buttons and adapts the wake interval based on the current page and power source.

## Pages

| Index | Name | Description |
|-------|------|-------------|
| 0 | Dashboard | Existing v1.0 layout: header, hero, wind compass, barometer, rain |
| 1 | Clock | Large clock + info strip (this spec) |

Page 0 is the default on first boot. The framework supports adding more pages later by incrementing `NUM_PAGES` and adding a render function.

## Navigation

### Button Behavior

| Button | GPIO | Action |
|--------|------|--------|
| Left | 5 | Previous page (wraps from 0 to NUM_PAGES-1). Re-render from cached data, no data fetch. |
| Right | 4 | Next page (wraps from last to 0). Re-render from cached data, no data fetch. |
| Select | 3 | Data fetch + full refresh on current page. |

Page changes trigger a full redraw from RTC-cached data but no WiFi or API calls.

### Page Indicator

Small filled/unfilled dots centered at the bottom of each page. Rendered by a shared function called from all page renderers. Filled dot = current page.

### RTC Memory Additions

```
uint8_t currentPage = 0;     // Persists across deep sleep
bool    onUSBPower = false;   // Last known power state
uint16_t lastBatteryRaw = 0;  // Raw ADC reading for future battery display
int8_t  trendOutdoor = 0;     // -1 falling, 0 steady, 1 rising
int8_t  trendIndoor = 0;      // -1 falling, 0 steady, 1 rising
uint32_t lastFullRefresh = 0; // Epoch of last full refresh (replaces counter-based)
```

## Power Detection & Adaptive Tick Rate

### Hardware

- **GPIO1** (ADC1_CH0): VBAT_ADC — battery voltage through resistor divider
- **GPIO21**: VBAT_EN — TPS22916CYFPR load switch enable

### Read Sequence

On every data wake (~5 min):

1. `pinMode(PIN_VBAT_EN, OUTPUT)`
2. `digitalWrite(PIN_VBAT_EN, HIGH)`
3. `delayMicroseconds(100)` — TPS22916 settling time
4. `lastBatteryRaw = analogRead(PIN_VBAT_ADC)`
5. `digitalWrite(PIN_VBAT_EN, LOW)`
6. `onUSBPower = (lastBatteryRaw > USB_VOLTAGE_THRESHOLD)`

`USB_VOLTAGE_THRESHOLD` needs calibration with a multimeter. Starting estimate: ADC value corresponding to ~4.1V at the divider output.

### Wake Interval Selection

In `goToSleep()`:

| Current Page | Power Source | Wake Interval |
|-------------|-------------|---------------|
| Clock (1) | USB | 1 second |
| Clock (1) | Battery | 60 seconds |
| Dashboard (0) | Either | 60 seconds |
| Any future page | Either | 60 seconds (default) |

### Data Wake Trigger

Currently uses a wake counter (`wakeCounter % DATA_WAKE_EVERY_N`). This breaks with variable tick rates (5 wakes × 60s = 5 min, but 5 wakes × 1s = 5 seconds).

Change to elapsed-time based: compare `getEpochTime() - lastDataEpoch` against `DATA_WAKE_INTERVAL_S (300)`. This works regardless of tick rate. The `wakeCounter` still tracks clock-only vs data wakes but is checked against time, not count.

Similarly, full refresh triggers on elapsed time: `getEpochTime() - lastFullRefresh > FULL_REFRESH_INTERVAL_S (3600)`.

## Clock Page Layout

800×480 screen, divided into two zones:

```
+----------------------- 800px -----------------------+
|                                            [WiFi]   |
|                                                     |
|                    12:34 56                          |  ~58% height
|                          PM                         |  (clock area)
|               Thursday, April 17                    |
|                     o ● o                           |
+-----------------------------------------------------+
|   INDOOR    |    [icon]      |   OUTDOOR            |
|    72°  ↗   | Settled Fine   |    58°  →             |  ~42% height
|    48%      |                |    65%                |  (info strip)
|             |                |   ↑64  ↓42            |
+-----------------------------------------------------+
```

### Clock Area (Top ~58%)

**Time display:**
- On USB power: `HH:MM` in large Outfit Bold + seconds and AM/PM stacked vertically to the right
- On battery: `HH:MM PM` only (no seconds, can use even larger font)
- Centered horizontally and vertically in the clock area

**Date:** "Thursday, April 17" centered below the time in Outfit Regular.

**Status icons** (top-right corner):
- WiFi signal icon: always shown when connected, disconnected state when offline
- Stale data icon: warning triangle, shown only when last data fetch was >5 minutes ago. Not shown when data is fresh.

**Page dots:** Centered at bottom of clock area. Small circles, filled = current page.

### Info Strip (Bottom ~42%)

Three equal columns separated by 2px vertical lines. Horizontal 2px line at top separating from clock area.

**Left column — Indoor:**
- "INDOOR" label (small caps)
- Temperature centered, Outfit Bold ~28pt, with trend arrow to its right
- Humidity below in lighter weight
- No high/low

**Center column — Forecast:**
- Zambretti procedural weather icon (same 64×64 icons as dashboard)
- Forecast text below (e.g., "Settled Fine")
- If `zambretti_forecast` is null: show "—" with no icon

**Right column — Outdoor:**
- "OUTDOOR" label (small caps)
- Temperature centered, Outfit Bold ~28pt, with trend arrow to its right
- Humidity below
- High/low on bottom line: ↑64 ↓42

### Trend Arrows

Computed locally in `main.cpp` after each successful API fetch:
- Compare new `temp_outdoor` to `cachedObs.temp_outdoor` (pre-conversion value)
- If delta > 0.2°C: rising (↗)
- If delta < -0.2°C: falling (↘)
- Else: steady (→)
- Same for `temp_indoor`
- Stored as `int8_t trendOutdoor, trendIndoor` in RTC memory
- On first boot (no previous data): show steady

## Font Plan

Outfit TTF converted via Adafruit GFX `fontconvert` at needed sizes. Headers placed in `include/fonts/`.

| Usage | Font | Approx Size | Notes |
|-------|------|-------------|-------|
| Clock digits (USB) | Outfit Bold | ~72pt | HH:MM |
| Clock digits (battery) | Outfit Bold | ~96pt | HH:MM PM (no seconds, bigger) |
| Seconds | Outfit Light | ~24pt | Stacked right of clock |
| AM/PM | Outfit Medium | ~14pt | Below seconds |
| Date | Outfit Regular | ~14pt | Below clock |
| Temp values | Outfit Bold | ~28pt | Info strip |
| Labels | Outfit Medium | ~10pt | "INDOOR", "OUTDOOR" |
| Humidity/hilo | Outfit Regular | ~11pt | Below temp |
| Forecast text | Outfit Medium | ~10pt | Below icon |

Exact point sizes will be tuned during implementation. Only glyph subsets needed (numerals, letters, symbols) to minimize flash usage, though we have ample headroom at 29%.

## Data Changes

### WeatherObservation Struct

Add field:
- `float humidity_indoor` — parsed from `/latest` response

### JSON Parser

Add to `parseLatestObservation()`:
- `obs.humidity_indoor = safeFloat(doc["humidity_indoor"], -999);`

### Config Additions

```cpp
#define PIN_VBAT_ADC    1
#define PIN_VBAT_EN     21
#define CLOCK_WAKE_FAST_US  (1ULL * 1000000ULL)   // 1 second
#define USB_VOLTAGE_THRESHOLD  2800                 // ADC raw value, needs calibration
#define DATA_WAKE_INTERVAL_S   300                  // 5 minutes (replaces counter-based)
#define FULL_REFRESH_INTERVAL_S 3600                // 1 hour (replaces counter-based)
```

## File Changes Summary

| File | Change |
|------|--------|
| `include/config.h.example` | Add VBAT pins, fast wake interval, time-based data wake constants |
| `include/config.h` | Same additions |
| `src/weather_data.h` | Add `humidity_indoor` to struct |
| `src/json_parser.cpp` | Parse `humidity_indoor` |
| `src/main.cpp` | Navigation framework, page-aware wake cycle, battery read, time-based data wake, trend computation |
| `src/renderer.cpp` | Add `renderPageDots()` shared function, call from dashboard render |
| `src/renderer_clock.cpp` (new) | Clock page renderer |
| `src/renderer_clock.h` (new) | Clock page header |
| `include/fonts/` (new dir) | Outfit font headers at various sizes |
| `test/test_json_parser/` | Add test for `humidity_indoor` parsing |

## Error Handling

| Condition | Behavior |
|-----------|----------|
| `zambretti_forecast` is null | Center column shows "—", no icon |
| `humidity_indoor` is null/missing | Show "—" for indoor humidity |
| Battery ADC read fails | Default `onUSBPower = false` (conservative: use 60s ticks) |
| No cached data on clock page | Show time and date, info strip shows "—" for all values |
| Page index corrupted (>= NUM_PAGES) | Reset to 0 |

## Out of Scope

- Additional pages beyond dashboard and clock (future work)
- Onboard SHT40 sensor reading (noted for future — GPIO I2C, address 0x44)
- Battery percentage display or low-battery warning (raw ADC stored for future use)
- OTA updates
- Buzzer alerts
