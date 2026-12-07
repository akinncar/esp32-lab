# btc-price

Shows the Bitcoin price on a Waveshare 4.2" e-paper module (400×300,
black/white), driven by an ESP32-S3 DevKitC-1. The price comes from CoinGecko
over Wi-Fi and updates every 5 minutes.

```
┌──────────────────────────────────────┐
│ BITCOIN                    BTC / USD │
├──────────────────────────────────────┤
│                                      │
│              $47,277                 │
│                                      │
│            ▲ +1.44%  24h             │
│ ──────────────────────────────────── │
│ R$ 267.310             Updated 14:32 │
└──────────────────────────────────────┘
```

The whole firmware is [src/main.cpp](src/main.cpp).

## Wiring

| Waveshare pin | ESP32-S3 | What it is |
|---------------|----------|------------|
| VCC  | 3V3     | power (3.3 V) |
| GND  | GND     | ground |
| DIN  | GPIO 11 | SPI data (MOSI) |
| CLK  | GPIO 12 | SPI clock (SCK) |
| CS   | GPIO 5  | chip select |
| DC   | GPIO 17 | data / command |
| RST  | GPIO 16 | reset |
| BUSY | GPIO 4  | busy signal |

These are the same GPIOs as the WeAct module in `esp32-playground`; only the
names printed on the module differ (WeAct's SDA and SCL are Waveshare's DIN and
CLK). If your module has a ninth pin, **PWR**, connect it to 3V3 too.

## Flash it

The Wi-Fi name and password live in `.env`, which git ignores. This asks for
them (the password stays hidden while you type) and writes the file:

```bash
./set-wifi.sh
```

You can also copy [.env.example](.env.example) to `.env` and edit it. The build
stops with a message if `.env` is missing.

Then, with the board plugged in over USB, from this folder:

```bash
python3 -m venv .venv && .venv/bin/pip install platformio
```

```bash
.venv/bin/pio run -t upload
```

Plug the cable into the board's **COM** USB-C port. Through the other one
(**USB**) the upload works, but the board stays in download mode afterwards
until you press **RST**, and the log doesn't come out there.

The venv command is only needed once. To watch the log:

```bash
.venv/bin/pio device monitor
```

## Settings

All at the top of [src/main.cpp](src/main.cpp):

| Setting | Default | |
|---------|---------|---|
| `REFRESH_MS` | 5 minutes | how often the price updates |
| `TIMEZONE` | `<-03>3` (Brasília) | for the "Updated" time |
| `FULL_REFRESH_EVERY` | 12 | every 12th update is a full refresh (the screen flashes) to clear ghosting; the others are partial |
| `Panel` | `GxEPD2_420_GDEY042T81` | the Waveshare 4.2" **V2**. For the older V1 module use `GxEPD2_420` |

## If the screen stays blank

- `Busy Timeout!` in the log usually means the wrong panel version: switch
  `Panel` between V2 and V1.
- Check that the ribbon cable on the back of the module is fully seated.
