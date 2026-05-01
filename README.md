# WaffleWeather ePaper Console

Hardware companion to the [WaffleWeather](https://github.com/timothybrown/WaffleWeather) project. ESP32-S3 firmware for a physical weather console built on the [Seeed Studio reTerminal E1001](https://www.seeedstudio.com/reTerminal-E1001-p-6534.html) — a 7.5" monochrome e-ink display (800x480) with integrated ESP32-S3, battery, and buttons.

Connects over WiFi to a WaffleWeather backend (running on a Raspberry Pi or similar) to display current conditions, 12-hour pressure history, wind compass, forecast, and rain data.

![WaffleWeather ePaper Console](docs/console.jpg)

## Dashboard Layout

```
+-------------------------------------------------------+
| WaffleWeather         12:34 PM       Updated 2m ago   |
+-------------------------------------------------------+
|                                                       |
|    72.3*F                         [sun] Settled Fine  |
|    In: 68.1*F                                         |
|    Feels 70.1*  Dew 58.2*  Hum 49%                   |
|                                                       |
+------------------+--------------------+---------------+
|                  |                    |               |
|       N          | BAROMETER         | RAIN          |
|    NW   NE       |  .. . .           |  0.00 in/h    |
|   W  8.5  E      |    .. ... .       |  Today 0.52   |
|    SW   SE       |  1019.2 hPa ▲     |  Month 2.1    |
|       S          |                   |               |
|   Gust 12.3      |                   |               |
+------------------+--------------------+---------------+
```

## How It Works

The device spends ~97% of its time in deep sleep:

- **Every 60 seconds:** Wake, tick the clock, partial refresh, sleep. No WiFi.
- **Every 5 minutes:** Wake, connect WiFi (~1s with BSSID caching), fetch weather data, update display, sleep.
- **Every hour:** Full display refresh to clear e-ink ghosting.
- **Button press:** Immediate wake. Left/right change pages; Select fetches data.

## Hardware

| Component | Details |
|-----------|---------|
| Device | [Seeed Studio reTerminal E1001](https://www.seeedstudio.com/reTerminal-E1001-p-6534.html) |
| Display | 7.5" GDEY075T7, 800x480, monochrome e-ink (UC8179 driver) |
| MCU | ESP32-S3 (240MHz, 320KB RAM, 8MB Flash, 8MB PSRAM) |
| Battery | 2,000 mAh Li-Po (~3 month standby) |
| Buttons | Left (GPIO5), Right (GPIO4), Select (GPIO3) |
| Serial | USB via Serial1 (GPIO44 RX, GPIO43 TX) |
| ePaper SPI | SCK=7, MOSI=9, CS=10, DC=11, RST=12, BUSY=13 |

## Prerequisites

- [PlatformIO CLI](https://platformio.org/install/cli)
- A running [WaffleWeather](https://github.com/timothybrown/WaffleWeather) backend accessible over WiFi
- Seeed Studio reTerminal E1001

## Setup

1. Clone this repo and install dependencies:

```bash
cd WaffleWeatherConsole
pio pkg install
```

2. Copy `include/config.h.example` to `include/config.h` and fill in your settings:

```cpp
#define WIFI_SSID       "your-ssid"
#define WIFI_PASSWORD   "your-password"
#define API_BASE_URL    "http://waffleweather.local"
#define MDNS_HOSTNAME   "waffleweather"
#define API_FALLBACK_IP "192.168.1.XXX"
```

`config.h` is gitignored to protect credentials.

3. Build and flash:

```bash
pio run -e seeed_xiao_esp32s3 --target upload
```

4. Monitor serial output:

```bash
pio device monitor
```

## Button Controls

| Button | Action |
|--------|--------|
| Left | Previous page |
| Right | Next page |
| Select | Data fetch + full refresh |

## Running Tests

Unit tests for pure logic (conversions, JSON parsing, icon selection, time formatting, render-symbol layout) run natively on the host machine:

```bash
pio test -e native
```

## Project Structure

```
WaffleWeatherConsole/
  platformio.ini              # PlatformIO config (ESP32-S3 + native test)
  include/
    config.h                  # WiFi, API, pin defs, timing (gitignored)
    layout.h                  # Screen zone geometry (800x480)
  src/
    main.cpp                  # Wake cycle: clock/data/button -> render -> sleep
    wifi_manager.cpp/h        # WiFi with BSSID caching for fast reconnect
    api_client.cpp/h          # HTTP GET for latest observations + daily/hourly data
    api_time.cpp/h            # Station-day UTC range formatting for daily queries
    json_parser.cpp/h         # ArduinoJson v7 deserialization
    weather_data.h            # Data structs (observation, pressure history, etc.)
    weather_values.cpp/h      # Missing-value, fail-count, and retry policy helpers
    units.cpp/h               # Metric/imperial conversions
    display.cpp/h             # GxEPD2 init with HSPI + selectSPI
    renderer.cpp/h            # Dashboard zone renderers (header, hero, compass, chart, rain)
    renderer_clock.cpp/h      # Clock page renderer
    render_helpers.cpp/h      # Shared GFX drawing helpers
    render_symbols.cpp/h      # Pure trend-symbol selection and geometry helpers
    icons.cpp/h               # Procedural weather icon drawing + Zambretti mapping
    time_utils.cpp/h          # NTP sync, clock increment, time formatting
  test/
    test_api_time/            # Station-day UTC range tests (4)
    test_native/              # Time utility tests (7)
    test_json_parser/         # JSON parsing tests (11)
    test_units/               # Unit conversion tests (6)
    test_icons/               # Icon selection tests (11)
    test_weather_values/      # Missing-value and policy tests (4)
    test_render_symbols/      # Trend-symbol layout tests (5)
  docs/
    superpowers/
      specs/                  # Design specification
      plans/                  # Implementation plan
```

## Dependencies

| Library | Version | Purpose |
|---------|---------|---------|
| [GxEPD2](https://github.com/ZinggJM/GxEPD2) | ^1.6 | E-ink driver (class: `GxEPD2_750_GDEY075T7`) |
| [ArduinoJson](https://arduinojson.org/) | ^7.3 | JSON parsing |
| [Adafruit GFX](https://github.com/adafruit/Adafruit-GFX-Library) | ^1.12 | Font rendering + drawing primitives |
| [Adafruit BusIO](https://github.com/adafruit/Adafruit_BusIO) | ^1.16 | SPI abstraction |

HTTPClient, WiFi, and ESPmDNS are built into the ESP32 Arduino framework.

## API Endpoints Used

| Endpoint | Frequency | Purpose |
|----------|-----------|---------|
| `GET /api/v1/observations/latest` | Every 5 min | Current weather conditions |
| `GET /api/v1/observations/daily?start=...&end=...` | Every 5 min | Station-day high and low temperatures |
| `GET /api/v1/observations/hourly?start=...&end=...` | Every hour | 12h pressure history for barometer chart |

## Technical Notes

- **Partial refresh after deep sleep:** Uses `display.powerOff()` (not `hibernate()`) to preserve the UC8179 controller's SRAM. First boot establishes a baseline with `display.init(true)` + `display.display(false)`. Subsequent boots use `display.init(false)` + `display.display(true)` for fast differential refresh.
- **Full buffer redraw:** The ESP32 framebuffer (48KB) is lost on deep sleep, so the full dashboard is redrawn from RTC-cached data on every wake. The controller SRAM preserves the "old" image for differential comparison.
- **Station time:** `TZ_INFO` should be the POSIX equivalent of the backend's `WW_STATION_TIMEZONE`. Daily high/low requests use the station-local day converted to UTC API bounds.
- **HSPI requirement:** The reTerminal E1001 requires `SPIClass hspi(HSPI)` with explicit `display.epd2.selectSPI()` — standard `SPI.begin()` does not work.
- **Serial1:** USB serial is on `Serial1` (GPIO44/43), not the default `Serial`.

## Future

- Multi-page navigation via left/right buttons, select to confirm (UV/solar, lightning, indoor detail, historical charts)
- Buzzer alerts for NWS severe weather warnings
- External RTC (CR1220) for more precise wake timing
- microSD logging for offline data capture
