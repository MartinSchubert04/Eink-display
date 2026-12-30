#include <Arduino.h>
#include <ESPmDNS.h>
#include <Fonts/FreeSans12pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <GxEPD2_BW.h>
#include <Preferences.h>
#include <SPI.h>
#include <WebServer.h>
#include <WiFi.h>

#if !__has_include("config.h")
#error "Falta include/config.h: copia config.example.h y pone tu red"
#endif
#include "config.h"

// GPIO5 es el MISO por defecto del C3; aca es DC, asi que el SPI va sin MISO.
constexpr int PIN_BUSY = 3, PIN_CLK = 4, PIN_DC = 5, PIN_DIN = 6, PIN_CS = 7, PIN_RST = 10;
constexpr char HOST[] = "eink";

GxEPD2_BW<PANEL, PANEL::HEIGHT> display(PANEL(PIN_CS, PIN_DC, PIN_RST, PIN_BUSY));
WebServer server(80);

// 1 bit por pixel, por filas, el bit mas alto a la izquierda, 1 = blanco.
constexpr size_t IMAGE_SIZE = PANEL::WIDTH / 8 * PANEL::HEIGHT;
uint8_t image[IMAGE_SIZE];
size_t received = 0;  // si pasa de IMAGE_SIZE, la imagen vino con otro tamano

extern const char indexHtml[] asm("_binary_web_index_html_start");

// hibernate() apaga el panel: la imagen queda y no se desgasta.
template <typename F>
void draw(F paint) {
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    paint();
  } while (display.nextPage());
  display.hibernate();
}

void showMessage(const String &title, const String &line1, const String &line2) {
  draw([&] {
    display.setTextColor(GxEPD_BLACK);
    display.setFont(&FreeSansBold18pt7b);
    display.setCursor(24, 110);
    display.print(title);
    display.setFont(&FreeSans12pt7b);
    display.setCursor(24, 165);
    display.print(line1);
    display.setCursor(24, 200);
    display.print(line2);
  });
}

void onUpload() {
  HTTPUpload &up = server.upload();
  if (up.status == UPLOAD_FILE_START || up.status == UPLOAD_FILE_ABORTED) {
    received = 0;
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (received + up.currentSize <= IMAGE_SIZE) memcpy(image + received, up.buf, up.currentSize);
    received += up.currentSize;
  }
}

void onImage() {
  const size_t size = received;
  received = 0;
  if (size != IMAGE_SIZE) {
    server.send(400, "text/plain", "La imagen tiene que medir " + String(IMAGE_SIZE) + " bytes");
    return;
  }
  draw([] { display.drawBitmap(0, 0, image, PANEL::WIDTH, PANEL::HEIGHT, GxEPD_WHITE, GxEPD_BLACK); });
  server.send(200, "text/plain", "ok");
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
  SPI.begin(PIN_CLK, -1, PIN_DIN, -1);
  // Reset de 2 ms: con uno largo, las placas Waveshare le cortan la alimentacion al panel.
  display.init(0, true, 2, false);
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
