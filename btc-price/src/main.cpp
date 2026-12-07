#include <Arduino.h>
#include <ArduinoJson.h>
#include <GxEPD2_BW.h>
#include <HTTPClient.h>
#include <SPI.h>
#include <U8g2_for_Adafruit_GFX.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

#include "wifi_env.h"  // generated from .env by scripts/wifi_env.py

// Wiring (Waveshare e-paper -> ESP32-S3), see README.md
#define EPD_MOSI 11  // DIN
#define EPD_SCK  12  // CLK
#define EPD_CS    5
#define EPD_DC   17
#define EPD_RST  16
#define EPD_BUSY  4

// Waveshare 4.2" V2 (400x300, black/white, SSD1683). For the older V1 module
// replace both names with GxEPD2_420.
typedef GxEPD2_420_GDEY042T81 Panel;

const char *PRICE_URL =
    "https://api.coingecko.com/api/v3/simple/price"
    "?ids=bitcoin&vs_currencies=usd,brl&include_24hr_change=true";
const char *TIMEZONE = "<-03>3";  // Brasília time (POSIX TZ string)

const uint32_t REFRESH_MS = 5UL * 60 * 1000;
const uint32_t RETRY_MS = 60UL * 1000;
// Partial refreshes don't flash but leave ghosting, so every Nth one is full.
const int FULL_REFRESH_EVERY = 12;

GxEPD2_BW<Panel, Panel::HEIGHT> display(Panel(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));
U8G2_FOR_ADAFRUIT_GFX u8g2;

struct Price {
  long usd;
  long brl;
  float change24h;  // percent, USD
};

// 47277 -> "47,277"
String grouped(long value, char separator) {
  String digits = String(value);
  String out;
  for (unsigned i = 0; i < digits.length(); i++) {
    if (i > 0 && (digits.length() - i) % 3 == 0) out += separator;
    out += digits[i];
  }
  return out;
}

// u8g2.setFont() switches back to drawing a background box behind each glyph,
// which turns white text on the black header into white squares.
void useFont(const uint8_t *font) {
  u8g2.setFont(font);
  u8g2.setFontMode(1);  // transparent: only the glyph's own pixels
}

void drawCentered(const char *text, int16_t baselineY) {
  u8g2.setCursor((display.width() - u8g2.getUTF8Width(text)) / 2, baselineY);
  u8g2.print(text);
}

void drawRight(const char *text, int16_t rightX, int16_t baselineY) {
  u8g2.setCursor(rightX - u8g2.getUTF8Width(text), baselineY);
  u8g2.print(text);
}

void drawHeader() {
  display.fillRect(0, 0, display.width(), 46, GxEPD_BLACK);
  u8g2.setForegroundColor(GxEPD_WHITE);
  useFont(u8g2_font_helvB18_tf);
  u8g2.setCursor(14, 32);
  u8g2.print("BITCOIN");
  useFont(u8g2_font_helvR14_tf);
  drawRight("BTC / USD", display.width() - 14, 30);
  u8g2.setForegroundColor(GxEPD_BLACK);
}

void showMessage(const char *line1, const char *line2) {
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    drawHeader();
    useFont(u8g2_font_helvB18_tf);
    drawCentered(line1, 150);
    useFont(u8g2_font_helvR14_tf);
    drawCentered(line2, 185);
  } while (display.nextPage());
  display.powerOff();
}

void showPrice(const Price &price, bool fullRefresh) {
  String usd = "$" + grouped(price.usd, ',');
  String brl = "R$ " + grouped(price.brl, '.');
  char change[24];
  snprintf(change, sizeof(change), "%+.2f%%  24h", price.change24h);
  char updated[24] = "";
  struct tm now;
  if (getLocalTime(&now, 0)) strftime(updated, sizeof(updated), "Updated %H:%M", &now);

  if (fullRefresh) display.setFullWindow();
  else display.setPartialWindow(0, 0, display.width(), display.height());
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    drawHeader();

    // The biggest font that leaves a margin, so a 7-digit price still fits
    const uint8_t *priceFonts[] = {u8g2_font_logisoso58_tr, u8g2_font_logisoso50_tr,
                                   u8g2_font_logisoso42_tr, u8g2_font_logisoso32_tr};
    for (const uint8_t *font : priceFonts) {
      useFont(font);
      if (u8g2.getUTF8Width(usd.c_str()) <= display.width() - 28) break;
    }
    drawCentered(usd.c_str(), 142);

    // Arrow + 24 h change, centered together
    useFont(u8g2_font_helvB24_tf);
    const int16_t arrow = 18, gap = 12;
    int16_t x = (display.width() - (arrow + gap + u8g2.getUTF8Width(change))) / 2;
    const int16_t bottom = 198, top = bottom - arrow;
    if (price.change24h >= 0)
      display.fillTriangle(x, bottom, x + arrow, bottom, x + arrow / 2, top, GxEPD_BLACK);
    else
      display.fillTriangle(x, top, x + arrow, top, x + arrow / 2, bottom, GxEPD_BLACK);
    u8g2.setCursor(x + arrow + gap, 200);
    u8g2.print(change);

    display.drawFastHLine(14, 234, display.width() - 28, GxEPD_BLACK);
    useFont(u8g2_font_helvB18_tf);
    u8g2.setCursor(14, 272);
    u8g2.print(brl);
    useFont(u8g2_font_helvR14_tf);
    drawRight(updated, display.width() - 14, 270);
  } while (display.nextPage());
  // Not hibernate(): the panel has to keep the image for the next partial refresh
  display.powerOff();
}

bool connectWifi() {
  Serial.printf("Wi-Fi: connecting to %s\n", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) delay(500);
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi: failed");
    return false;
  }
  Serial.printf("Wi-Fi: connected, %s\n", WiFi.localIP().toString().c_str());
  configTzTime(TIMEZONE, "pool.ntp.org", "time.google.com");
  return true;
}

bool fetchPrice(Price &price) {
  WiFiClientSecure client;
  client.setInsecure();  // public price data, so the certificate isn't checked
  HTTPClient http;
  http.setTimeout(10000);
  if (!http.begin(client, PRICE_URL)) return false;
  int status = http.GET();
  if (status != HTTP_CODE_OK) {
    Serial.printf("Price: HTTP %d\n", status);
    http.end();
    return false;
  }
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, http.getString());
  http.end();
  JsonVariant btc = doc["bitcoin"];
  if (error || !btc["usd"].is<float>() || !btc["brl"].is<float>()) {
    Serial.println("Price: unexpected response");
    return false;
  }
  price.usd = lroundf(btc["usd"].as<float>());
  price.brl = lroundf(btc["brl"].as<float>());
  price.change24h = btc["usd_24h_change"] | 0.0f;
  Serial.printf("Price: $%ld, R$ %ld, %+.2f%%\n", price.usd, price.brl, price.change24h);
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(200);

  SPI.begin(EPD_SCK, -1, EPD_MOSI, EPD_CS);
  display.init(115200, true, 2, false);  // 2 ms reset pulse, for Waveshare modules
  display.setRotation(0);                // landscape, 400x300
  u8g2.begin(display);

  showMessage("Connecting to Wi-Fi", WIFI_SSID);
}

void loop() {
  static int shown = 0;           // prices drawn so far
  static bool errorShown = false;

  const char *problem = nullptr;
  Price price;
  if (WiFi.status() != WL_CONNECTED && !connectWifi()) problem = "Wi-Fi failed, check .env";
  else if (!fetchPrice(price)) problem = "Couldn't get the price";

  if (!problem) {
    showPrice(price, shown % FULL_REFRESH_EVERY == 0);
    shown++;
    errorShown = false;
    delay(REFRESH_MS);
    return;
  }
  // Before the first price there's nothing worth keeping on screen. After it,
  // the last price stays, and its "Updated" time shows how old it is.
  if (shown == 0 && !errorShown) {
    showMessage(problem, "Trying again every minute");
    errorShown = true;
  }
  delay(RETRY_MS);
}
