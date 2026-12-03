# esp32-todo

Press the **BOOT** button on an ESP32-S3 DevKitC-1 and the onboard RGB LED
changes color: off → red → green → blue → off.

The whole firmware is [src/main.cpp](src/main.cpp).

## Flash it

With the board plugged in over USB, from this folder:

```bash
python3 -m venv .venv && .venv/bin/pip install platformio
```

```bash
.venv/bin/pio run -t upload
```

The first command is only needed once. The upload port is detected automatically.

## Pins

| What       | GPIO |
|------------|------|
| BOOT button | 0   |
| RGB LED    | 48   |

Some ESP32-S3 DevKitC-1 v1.1 boards have the LED on GPIO 38. If nothing lights
up, replace `RGB_BUILTIN` with `38` in `src/main.cpp`.
