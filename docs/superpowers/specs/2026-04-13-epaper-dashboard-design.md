# WaffleWeather ePaper Console — Dashboard Design Spec

## Overview

ESP32-S3 firmware for a physical weather console using a Seeed Studio reTerminal E1001 (7.5" monochrome e-ink, 800x480). Connects to a WaffleWeather backend over WiFi to display current conditions, 6-hour pressure history, wind compass, forecast, and rain data. Updates weather data every 5 minutes and refreshes a clock every 60 seconds using a two-tier deep sleep wake cycle.

---

## Hardware: reTerminal E1001

| Spec | Value |
|------|-------|
| Display | 7.5" monochrome ePaper (GDEY075T7), 800x480 |
| Driver IC | UC8179 |
| GxEPD2 class | `GxEPD2_750_GDEY075T7` |
| Partial refresh | ~450ms |
| Full refresh | ~1.2s |
| MCU | ESP32-S3 (integrated) |
| Battery | 2,000 mAh 3.7V Li-Po |
| Connectivity | WiFi 2.4 GHz, BLE, USB-C |
| Buttons | 3 tactile: GPIO5 (left), GPIO4 (middle), GPIO3 (right), active-low |
| Buzzer | GPIO45 (future use) |
| microSD | Up to 64GB FAT32 |
| RTC battery | CR1220 holder (not populated by default) |

### ePaper SPI Pins

| Signal | GPIO |
|--------|------|
| SCK | 7 |
| MOSI | 9 |
| CS | 10 |
| DC | 11 |
| RST | 12 |
| BUSY | 13 |

SPI must use HSPI bus with explicit `selectSPI`:
```cpp
SPIClass hspi(HSPI);
hspi.begin(PIN_SCK, -1, PIN_MOSI, -1);
display.epd2.selectSPI(hspi, SPISettings(2000000, MSBFIRST, SPI_MODE0));
```

### Serial

USB serial uses `Serial1` on GPIO44 (RX) / GPIO43 (TX), NOT the default `Serial`:
```cpp
Serial1.begin(115200, SERIAL_8N1, 44, 43);
```
Use `Serial1` for all logging throughout the firmware.

---

## Dependencies

| Library | Version | Purpose |
|---------|---------|---------|
| GxEPD2 | ^1.6 | E-ink driver (`GxEPD2_750_GDEY075T7`) |
| ArduinoJson | ^7.3 | JSON parsing (v7 API) |
| Adafruit GFX | ^1.12 | Font rendering + drawing primitives |
| Adafruit BusIO | ^1.16 | SPI abstraction (GFX dependency) |

HTTPClient, WiFi, and ESPmDNS are built into the ESP32 Arduino framework.

### PlatformIO

- Board: `seeed_xiao_esp32s3`
- Framework: Arduino

---

## WaffleWeather Backend

The firmware is a read-only API client. No backend changes needed.

**Base URL:** `http://waffleweather.local:8000` (with hardcoded IP fallback)

Optional `X-API-Key` header if `WW_API_KEY` is configured on the backend.

### Endpoints Used

| Endpoint | When | Purpose |
|----------|------|---------|
| `GET /api/v1/observations/latest` | Every data wake (5 min) | Current conditions |
| `GET /api/v1/observations/hourly?start=...&end=...` | Once per hour | 6h pressure history for barometer chart |

### Fields Consumed from `/latest`

| Field | Used in |
|-------|---------|
| `temp_outdoor` | Hero temp |
| `temp_indoor` | Indoor temp |
| `feels_like` | Hero secondary |
| `dewpoint` | Hero secondary |
| `humidity_outdoor` | Hero secondary |
| `pressure_rel` | Barometer value + trend |
| `wind_speed` | Compass center |
| `wind_gust` | Below compass |
| `wind_dir` | Compass dot position |
| `rain_rate` | Rain zone |
| `rain_daily` | Rain zone |
| `rain_monthly` | Rain zone |
| `zambretti_forecast` | Forecast text + icon selection |
| `timestamp` | "Updated Xm ago" in header |

### Fields from `/hourly`

| Field | Used in |
|-------|---------|
| `bucket` | X-axis position in barometer chart |
| `pressure_rel_avg` | Y-axis value in barometer chart |

### Unit Conversions (local on ESP32)

All API data arrives metric. Convert based on user preference (default: imperial).

| Metric | Imperial | Formula |
|--------|----------|---------|
| °C | °F | `F = C * 9/5 + 32` |
| km/h | mph | `mph = kmh * 0.621371` |
| hPa | inHg | `inHg = hPa * 0.02953` |
| mm | in | `in = mm * 0.03937` |

---

## Wake Cycle & Power Strategy

### Clock Wake (every 60 seconds)

```
Deep Sleep (60s timer)
  -> Wake
  -> Increment clock from RTC memory
  -> Partial refresh clock area only (~450ms)
  -> Deep Sleep
```

No WiFi, no API calls. Just a clock tick.

### Data Wake (every 5 minutes — every 5th wake)

```
Deep Sleep (triggered by wake counter)
  -> Wake
  -> WiFi connect (cached BSSID ~1s)
  -> NTP sync (once per day)
  -> GET /api/v1/observations/latest
  -> GET /api/v1/observations/hourly (cached hourly)
  -> Parse JSON
  -> Compare with last rendered values
  -> Partial refresh dirty zones
  -> Full refresh every hour (clears ghosting)
  -> Deep Sleep
```

### RTC Memory (survives deep sleep)

```
bootCount, wakeType (clock vs data)
lastDataTimestamp (skip refresh if unchanged)
wifiBSSID[6], wifiChannel (fast reconnect)
lastNtpSync (re-sync once per day)
lastHourlyFetch (pressure history cached hourly)
apiFailCount (escalating error behavior)
currentPage (button-selected page, future use)
clockMinutes (incremented each clock wake, corrected on NTP sync)
lastRenderedValues[] (dirty-zone detection)
```

### Button Behavior

| Button | Action |
|--------|--------|
| Left (GPIO5) | Previous page (future, no-op for now) |
| Middle (GPIO4) | Force immediate full data refresh |
| Right (GPIO3) | Next page (future, no-op for now) |

Buttons wake from deep sleep via `esp_sleep_enable_ext1_wakeup()`. On button wake, always do a full data refresh regardless of the 5-minute timer.

---

## Screen Layout (800 x 480)

```
+-------------------------------------------------------+
| WaffleWeather              12:34 PM      Updated 2m   |  32px
+-------------------------------------------------------+
|                                                       |
|    72.3°F                          [sun] Settled Fine |
|    In: 68.1°F                                         |
|    Feels 70.1°  Dew 58.2°  Hum 49%                   |
|                                                       |  ~170px
+------------------+--------------------+---------------+
|                  |                    |               |
|       N          | ..  . .           | RAIN          |
|    NW   NE       |   ..  ... .  .   |  0.0 in/h     |
|   W  8.5  E      | .          . .  . |  Today 0.52   |
|    SW   SE       |                   |  Month 2.1    |
|       S          | 1019.2 hPa  ^     |               |
|   Gust 12.3      | ---6h history---  |               |
|                  |                    |               |  ~278px
+------------------+--------------------+---------------+
```

### Zone Coordinates

| Zone | x | y | w | h |
|------|---|---|---|---|
| Header | 0 | 0 | 800 | 32 |
| Hero (temp + forecast) | 0 | 32 | 800 | 170 |
| Wind compass | 0 | 202 | 266 | 278 |
| Barometer chart | 266 | 202 | 288 | 278 |
| Rain | 554 | 202 | 246 | 278 |

### Typography

| Role | Font | Size |
|------|------|------|
| Outdoor temp | FreeSansBold | 60px |
| Indoor temp | FreeSans | 18px |
| Secondary values (feels, dew, hum) | FreeSans | 16px |
| Zambretti text | FreeSansBold | 20px |
| Wind speed (compass center) | FreeSansBold | 28px |
| Barometer value | FreeSansBold | 24px |
| Rain values | FreeSans | 18px |
| Zone labels | FreeMono | 11px, ALL CAPS |
| Header/clock | FreeSansBold | 16px |

### Visual Encoding

| Element | Approach |
|---------|----------|
| Temperature extremes (>95F / <32F) | Inverted badge (white on black) |
| Barometer trend | Arrow: up rising, down falling, right steady. Bold for rapid change (>2 hPa/3h) |
| Wind compass | 2px outer ring, cardinal labels bold, filled dot on ring at bearing, speed centered |
| Rain active | Thicker border on rain zone when rate > 0 |
| Stale data (>10 min) | Dashed zone border + "(stale)" label |
| Weather icons | 1-bit bitmaps, 64x64px, 6 icons in PROGMEM |

### Weather Icons (1-bit, 64x64px)

| Icon | Visual | Zambretti match (priority order) |
|------|--------|----------------------------------|
| Storm | Cloud + lightning bolt | "storm", "violent" |
| Heavy rain | Cloud + thick rain | "rain", "wet" (not "less") |
| Rain | Cloud + rain lines | "rain at times", "rain likely", "showers" |
| Cloudy | Filled cloud outline | "cloudy", "overcast" |
| Partly cloudy | Sun behind cloud | "less settled", "change", "becoming" |
| Sun | Circle with radiating lines | "fine", "settled", "fair", default |

### Wind Compass

- Outer ring: 2px circle, ~100px radius
- Cardinal labels (N/E/S/W) bold, intercardinal (NE/SE/SW/NW) regular
- 16 tick marks at 22.5 degree intervals
- Direction: filled black dot on ring at bearing angle
- Center: speed in large bold font, unit below
- Below compass: "GUST XX.X" in medium font

### Barometer Chart

- ~250x200px chart area within barometer zone
- 6 hours of data from `/observations/hourly` (6-7 data points)
- Filled dots connected by 1px lines
- Most recent dot has concentric ring (double circle)
- Y-axis auto-scales with +/-1 hPa padding
- Dotted gridline at 3h mark
- Labels: "6h" left, "now" right, min/max on Y axis
- Current value below chart in large font + trend arrow

---

## Partial Refresh Strategy

### Dirty-Zone Tracking

Each data wake compares new values against `lastRenderedValues[]` in RTC memory.

| Zone | Triggers redraw when... |
|------|------------------------|
| Header/clock | Every clock wake (60s) — always dirty |
| Hero temp | Outdoor temp, indoor temp, feels like, dewpoint, or humidity changes |
| Hero forecast | Zambretti text changes |
| Wind compass | Direction or speed or gust changes |
| Barometer | Pressure value changes; chart redrawn only on hourly fetch |
| Rain | Rate, daily, or monthly totals change |

### Refresh Schedule

| Trigger | Refresh type | Duration |
|---------|-------------|----------|
| Clock wake (60s) | Partial — clock area only | ~450ms |
| Data wake (5 min), zones dirty | Partial — each dirty zone | ~450ms each |
| Every hour (12th data wake) | Full refresh — clears ghosting | ~1.2s |
| Button press | Full data fetch + full refresh | ~1.2s + network time |

---

## Error Handling

| Failure | Behavior |
|---------|----------|
| WiFi fails (3 retries) | "WiFi Error" in header, keep last data, fall back to clock-only wakes, retry on next 5-min cycle |
| mDNS fails | Fall back to hardcoded IP address |
| API timeout / 5xx | Keep display as-is, "(offline)" in header, normal sleep |
| 3+ consecutive API failures | Redraw with "--" placeholders, extend sleep to 1 min between retries |
| API 401/403 | "API Key Error" in header |
| Null sensor field | Display "--" for that value |
| Stale data (>10 min old) | Dashed border on affected zones + "(stale)" label |
| Clock drift | Corrected on next successful NTP sync |

The display should always show something useful. Last-known-good data with a staleness indicator beats a blank screen. Clock keeps ticking even when offline.

---

## File Structure

```
WaffleWeatherConsole/
  platformio.ini
  include/
    config.h                    # WiFi, API URL/key, units, intervals, pins
    layout.h                    # Zone geometry constants (x, y, w, h)
  src/
    main.cpp                    # Wake -> decide type -> fetch/render -> sleep
    wifi_manager.cpp/h          # WiFi with BSSID caching + mDNS + IP fallback
    api_client.cpp/h            # HTTP GET for latest + hourly
    weather_data.h              # Structs: WeatherObservation, HourlyAggregate
    json_parser.cpp/h           # ArduinoJson v7 deserialization
    units.cpp/h                 # Metric/imperial conversions
    display.cpp/h               # GxEPD2 init, full/partial refresh orchestration
    renderer.cpp/h              # All zone rendering (hero, compass, chart, rain)
    icons.cpp/h                 # 1-bit weather icon bitmaps (6 icons, 64x64)
    fonts.h                     # Adafruit GFX font declarations
    time_utils.cpp/h            # NTP sync, clock increment, time formatting
```

---

## Implementation Phases

### Phase 0: Toolchain & Hardware Verification
- Install PlatformIO, configure `platformio.ini`
- Flash a community example from `Handy4ndy/Handy-reTerminal-E1001`
- Verify display renders, buttons register, serial output works

### Phase 1: Project Skeleton
- `platformio.ini` with all deps
- `config.h` with pin definitions, WiFi credentials, API URL
- `layout.h` with zone coordinates
- `weather_data.h` with data structs
- Minimal `main.cpp` — boot, print to serial, deep sleep
- Verify: `pio run` compiles clean

### Phase 2: Connectivity
- WiFi manager with BSSID caching + retry
- NTP time sync
- API client (HTTP GET both endpoints, mDNS + IP fallback)
- JSON parser (ArduinoJson v7)
- Verify: parsed weather data prints to serial

### Phase 3: Display Foundation
- GxEPD2 init with `GxEPD2_750_GDEY075T7`
- Unit conversion functions
- Header renderer (title, clock, "updated X ago")
- Zone borders
- Verify: header + empty zones render on real display

### Phase 4: Zone Renderers
- Hero zone (outdoor temp, indoor temp, feels/dew/hum, forecast icon + text)
- Wind compass (ring, ticks, labels, direction dot, speed center, gust)
- Barometer 6h dot chart (scaling, gridlines, dots, trend arrow)
- Rain zone (rate, daily, monthly)
- Verify: full dashboard renders with live data

### Phase 5: Wake Cycle & Refresh
- Two-tier wake logic (clock vs data, counter in RTC memory)
- Dirty-zone tracking via RTC memory comparison
- Partial refresh for changed zones, full refresh hourly
- Button wake interrupts (middle = force refresh, left/right = no-op)
- Verify: device runs autonomously, clock ticks, data updates every 5 min

### Phase 6: Polish
- Error handling + stale data display
- Typography tuning from real display photos
- Power optimization

---

## Future Scope (not in this spec)

- **Multi-page navigation** via left/right buttons (UV/solar, lightning, indoor detail, historical charts)
- **Buzzer alerts** for NWS severe weather warnings
- **External RTC** (CR1220) for more precise wake timing
- **microSD logging** for offline data capture
- **Unit toggle** via settings page (metric/imperial)
