#include <Arduino.h>
#include <ESPmDNS.h>
#include <Adafruit_GFX.h>
#include <Fonts/FreeSans12pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <Sentinel.h>
#include <WebServer.h>
#include <WiFi.h>

#include <atomic>

#include "cron.h"
#include "epd.h"
#include "gallery.h"

constexpr char HOST[] = "eink";

WebServer server(80);
uint8_t image[epd::SIZE];

// Dibujar tarda 20 s, asi que va en su propia tarea. Mientras dura, `image` es de ella.
std::atomic<bool> drawing{false}, failed{false};
std::atomic<uint32_t> lastDraw{0};
uint32_t shown = 0;     // la de la lista que esta en pantalla; 0 si es otra
uint32_t position = 0;  // por donde va la rotacion

constexpr uint32_t MIN_GAP = 180000;  // Waveshare pide 3 minutos entre refrescos
Preferences prefs;
String cronText;       // vacio = no rotar
Cron cron;
int32_t utcOffset = 0;  // segundos; lo manda el navegador al elegir la frecuencia
time_t nextRun = 0;    // UTC; 0 = sin calcular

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

bool draw(const String &path, uint32_t id) {
  if (drawing) return false;
  File file = LittleFS.open(path);
  if (!file || file.read(image, sizeof image) != sizeof image) return false;
  file.close();

  drawing = true;
  const auto task = [](void *) {
    failed = !epd::show(image);
    if (failed) sentinel::error("la pantalla no respondio");
    lastDraw = millis();
    drawing = false;
    vTaskDelete(nullptr);
  };
  if (xTaskCreate(task, "draw", 4096, nullptr, 1, nullptr) != pdPASS) {
    drawing = false;
    return false;
  }
  if (shown != id) prefs.putUInt("shown", id);
  if (id && position != id) prefs.putUInt("position", id);
  shown = id;
  if (id) position = id;
  sentinel::info(id ? "dibujando la imagen %u" : "dibujando una imagen suelta", unsigned(id));
  return true;
}

void rotate() {
  const time_t now = time(nullptr);
  if (cronText.isEmpty() || now < 1700000000) return;  // todavia sin hora
  if (!nextRun) nextRun = cron.next(now + utcOffset) - utcOffset;
  if (now < nextRun || drawing || (lastDraw && millis() - lastDraw < MIN_GAP)) return;
  nextRun = 0;
  const uint32_t id = gallery::after(position);
  if (id && id != shown) draw(gallery::path(id), id);
}

void reportImages() {
  const size_t used = gallery::ids().size();
  sentinel::set("Imágenes", String(used) + " de " + (used + gallery::room()));
}

void reply(int code, const char *text) { server.send(code, "text/plain; charset=utf-8", text); }

void onState() {
  String json = "{\"drawing\":" + String(drawing ? "true" : "false") + ",\"failed\":" + (failed ? "true" : "false") + ",\"shown\":" + shown +
                ",\"room\":" + gallery::room() + ",\"cron\":\"" + cronText + "\",\"next\":" + static_cast<uint32_t>(nextRun) + ",\"images\":[";
  for (const uint32_t id : gallery::ids()) {
    if (!json.endsWith("[")) json += ',';
    json += id;
  }
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json + "]}");
}

size_t received = 0;

void onUpload() {
  static File file;
  HTTPUpload &up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    received = 0;
    file = LittleFS.open(gallery::UPLOAD, "w");
  } else if (up.status == UPLOAD_FILE_WRITE) {
    received += up.currentSize;
    if (received <= epd::SIZE) file.write(up.buf, up.currentSize);
  } else {
    file.close();
    if (up.status == UPLOAD_FILE_ABORTED) LittleFS.remove(gallery::UPLOAD);
  }
}

// UPLOAD es una imagen completa; si no, contesta el error y la borra.
bool uploaded() {
  File file = LittleFS.open(gallery::UPLOAD);
  const bool ok = received == epd::SIZE && file && file.size() == epd::SIZE;
  received = 0;
  file.close();
  if (!ok) {
    LittleFS.remove(gallery::UPLOAD);
    reply(400, "La imagen llegó incompleta o con otro tamaño.");
  }
  return ok;
}

void replyDrawing(bool ok) {
  if (ok) reply(202, "ok");
  else if (drawing) reply(409, "La pantalla todavía está dibujando. Esperá a que termine.");
  else reply(500, "No se pudo leer la imagen.");
}

void onShowOnce() {
  if (!uploaded()) return;
  if (!drawing) LittleFS.rename(gallery::UPLOAD, gallery::ONCE);
  replyDrawing(draw(gallery::ONCE, 0));
}

void onAdd() {
  if (!uploaded()) return;
  if (!gallery::room()) {
    LittleFS.remove(gallery::UPLOAD);
    return reply(507, "No entran más imágenes. Quitá alguna de la lista.");
  }
  const uint32_t id = gallery::add(strtoul(server.arg("id").c_str(), nullptr, 10));
  reportImages();
  if (id) server.send(201, "text/plain", String(id));
  else reply(500, "No se pudo guardar la imagen.");
}

// Corre `action` con el id pedido, si esta en la lista.
template <void (*action)(uint32_t)>
void withImage() {
  const uint32_t id = strtoul(server.arg("id").c_str(), nullptr, 10);
  if (gallery::has(id)) action(id);
  else reply(404, "Esa imagen ya no está en la lista.");
}

void sendImage(uint32_t id) {
  File file = LittleFS.open(gallery::path(id));
  server.sendHeader("Cache-Control", "max-age=31536000, immutable");
  server.streamFile(file, "application/octet-stream");
}

void showImage(uint32_t id) { replyDrawing(draw(gallery::path(id), id)); }

void removeImage(uint32_t id) {
  if (!gallery::remove(id)) return reply(500, "No se pudo quitar la imagen.");
  reportImages();
  if (shown == id) prefs.putUInt("shown", shown = 0);
  reply(200, "ok");
}

void onSchedule() {
  const String text = server.arg("cron");
  Cron parsed;
  if (text.length() > 100 || (!text.isEmpty() && !parsed.parse(text.c_str()))) {
    return reply(400, "Ese cron no es válido. Son 5 campos: minuto, hora, día, mes y día de semana.");
  }
  cron = parsed;
  cronText = text;
  utcOffset = constrain(server.arg("offset").toInt(), -14 * 60, 14 * 60) * 60;
  nextRun = 0;
  prefs.putString("cron", cronText);
  prefs.putInt("offset", utcOffset);
  rotate();  // calcula el proximo
  onState();
}

void loadSettings() {
  prefs.begin("eink");
  shown = prefs.getUInt("shown", 0);
  position = prefs.getUInt("position", 0);
  utcOffset = prefs.getInt("offset", 0);
  cronText = prefs.isKey("cron") ? prefs.getString("cron") : "";
  if (!cron.parse(cronText.c_str())) cronText = "";
}

void connectWiFi() {
  // La antena del SuperMini anda mal a potencia maxima.
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t) { WiFi.setTxPower(WIFI_POWER_8_5dBm); }, ARDUINO_EVENT_WIFI_STA_START);
  sentinel::allowUpdateWhen([] { return !drawing.load(); });
  sentinel::begin(HOST);

  // Los avisos salen solo con una red nueva; despues no se pisa la imagen. Un firmware que
  // compilo el server no trae la red: usa la que ya tiene guardada la placa.
  const String known = prefs.getString("ssid");
  if (!sentinel::waitWiFi(20000)) {
    if (SENTINEL_WIFI_SSID[0] && known != SENTINEL_WIFI_SSID) showMessage("Sin WiFi", "No me pude conectar a", SENTINEL_WIFI_SSID);
    while (!sentinel::waitWiFi(20000)) {}
  }

  configTime(0, 0, "pool.ntp.org");
  MDNS.begin(HOST);
  MDNS.addService("http", "tcp", 80);
  const String ip = "http://" + WiFi.localIP().toString();
  sentinel::info("conectado: %s", ip.c_str());
  if (known != WiFi.SSID()) {
    showMessage("Conectado", String("http://") + HOST + ".local", ip);
    prefs.putString("ssid", WiFi.SSID());
  }
}

void setup() {
  Serial.begin(115200);
  epd::begin();
  if (!gallery::begin()) sentinel::error("no se pudo abrir la memoria de imagenes");
  reportImages();
  loadSettings();
  connectWiFi();

  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html; charset=utf-8", indexHtml); });
  server.on("/state", HTTP_GET, onState);
  server.on("/show", HTTP_POST, onShowOnce, onUpload);
  server.on("/images", HTTP_POST, onAdd, onUpload);
  server.on("/images/data", HTTP_GET, withImage<sendImage>);
  server.on("/images/show", HTTP_POST, withImage<showImage>);
  server.on("/images/remove", HTTP_POST, withImage<removeImage>);
  server.on("/schedule", HTTP_POST, onSchedule);
  server.begin();
}

void loop() {
  rotate();
  server.handleClient();
  delay(2);
}
