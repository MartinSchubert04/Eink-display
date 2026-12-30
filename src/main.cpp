#include <Arduino.h>
#include <ESPmDNS.h>
#include <Adafruit_GFX.h>
#include <Fonts/FreeSans12pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>

#include "epd.h"

#if !__has_include("config.h")
#error "Falta include/config.h: copia config.example.h y pone tu red"
#endif
#include "config.h"

constexpr char HOST[] = "eink";

WebServer server(80);
uint8_t image[epd::SIZE];
size_t received = 0;  // si pasa de epd::SIZE, la imagen vino con otro tamano

extern const char indexHtml[] asm("_binary_web_index_html_start");

void showMessage(const String &title, const String &line1, const String &line2) {
  GFXcanvas1 canvas(epd::WIDTH, epd::HEIGHT);
  canvas.setTextColor(1);
  canvas.setFont(&FreeSansBold18pt7b);
  canvas.setCursor(24, 110);
  canvas.print(title);
  canvas.setFont(&FreeSans12pt7b);
  canvas.setCursor(24, 165);
  canvas.print(line1);
  canvas.setCursor(24, 200);
  canvas.print(line2);

  memset(image, 0, sizeof image);
  for (int y = 0; y < epd::HEIGHT; y++) {
    for (int x = 0; x < epd::WIDTH; x++) {
      const uint8_t color = canvas.getPixel(x, y) ? epd::BLACK : epd::WHITE;
      image[(y * epd::WIDTH + x) / 4] |= color << (6 - x % 4 * 2);
    }
  }
  epd::show(image);
}

void onUpload() {
  HTTPUpload &up = server.upload();
  if (up.status == UPLOAD_FILE_START || up.status == UPLOAD_FILE_ABORTED) {
    received = 0;
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (received + up.currentSize <= sizeof image) memcpy(image + received, up.buf, up.currentSize);
    received += up.currentSize;
  }
}

void onImage() {
  const size_t size = received;
  received = 0;
  if (size != sizeof image) {
    server.send(400, "text/plain", "La imagen tiene que medir " + String(sizeof image) + " bytes");
  } else if (!epd::show(image)) {
    server.send(500, "text/plain", "La pantalla no responde");
  } else {
    server.send(200, "text/plain", "ok");
  }
}

bool tryWiFi() {
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  for (const uint32_t start = millis(); millis() - start < 20000; delay(100)) {
    if (WiFi.status() == WL_CONNECTED) return true;
  }
  return false;
}

void connectWiFi() {
  // La antena del SuperMini anda mal a potencia maxima.
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t) { WiFi.setTxPower(WIFI_POWER_8_5dBm); }, ARDUINO_EVENT_WIFI_STA_START);
  WiFi.persistent(false);
  WiFi.setHostname(HOST);
  WiFi.mode(WIFI_STA);

  // Los avisos salen solo con una red nueva; despues no se pisa la imagen.
  Preferences prefs;
  prefs.begin("eink");
  const bool newNetwork = prefs.getString("ssid") != WIFI_SSID;

  if (!tryWiFi()) {
    if (newNetwork) showMessage("Sin WiFi", "No me pude conectar a", WIFI_SSID);
    while (!tryWiFi()) {}
  }

  MDNS.begin(HOST);
  MDNS.addService("http", "tcp", 80);
  const String ip = "http://" + WiFi.localIP().toString();
  Serial.println(ip);
  if (newNetwork) {
    showMessage("Conectado", String("http://") + HOST + ".local", ip);
    prefs.putString("ssid", WIFI_SSID);
  }
}

void setup() {
  Serial.begin(115200);
  epd::begin();
  connectWiFi();

  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html; charset=utf-8", indexHtml); });
  server.on("/image", HTTP_POST, onImage, onUpload);
  server.begin();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) tryWiFi();
  server.handleClient();
  delay(2);
}
