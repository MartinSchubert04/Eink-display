#include "epd.h"

#include <SPI.h>

namespace epd {
namespace {

constexpr int PIN_BUSY = 3, PIN_CLK = 4, PIN_DC = 5, PIN_DIN = 6, PIN_CS = 7, PIN_RST = 10;

void send(uint8_t command, const uint8_t *data, size_t size) {
  SPI.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
  digitalWrite(PIN_DC, LOW);
  digitalWrite(PIN_CS, LOW);
  SPI.write(command);
  digitalWrite(PIN_DC, HIGH);
  if (size) SPI.writeBytes(data, size);
  digitalWrite(PIN_CS, HIGH);
  SPI.endTransaction();
}

void send(uint8_t command, std::initializer_list<uint8_t> data = {}) { send(command, data.begin(), data.size()); }

// BUSY esta en bajo mientras el panel trabaja.
bool waitIdle(uint32_t timeout) {
  delay(5);
  for (const uint32_t start = millis(); millis() - start < timeout; delay(5)) {
    if (digitalRead(PIN_BUSY)) return true;
  }
  return false;
}

// Secuencia oficial de Waveshare (EPD_4in2g).
bool wake() {
  digitalWrite(PIN_RST, HIGH);
  delay(20);
  digitalWrite(PIN_RST, LOW);
  delay(2);  // con un pulso largo la placa le corta la alimentacion al panel
  digitalWrite(PIN_RST, HIGH);
  delay(200);
  send(0x4D, {0x78});
  send(0x00, {0x0F, 0x29});
  send(0x06, {0x0D, 0x12, 0x24, 0x25, 0x12, 0x29, 0x10});
  send(0x30, {0x08});
  send(0x50, {0x37});
  send(0x61, {WIDTH >> 8, WIDTH & 0xFF, HEIGHT >> 8, HEIGHT & 0xFF});
  send(0xAE, {0xCF});
  send(0xB0, {0x13});
  send(0xBD, {0x07});
  send(0xBE, {0xFE});
  send(0xE9, {0x01});
  send(0x04);
  return waitIdle(2000);
}

void sleep() {
  send(0x02, {0x00});
  waitIdle(2000);
  send(0x07, {0xA5});
}

}  // namespace

void begin() {
  digitalWrite(PIN_CS, HIGH);
  for (int pin : {PIN_CS, PIN_DC, PIN_RST}) pinMode(pin, OUTPUT);
  pinMode(PIN_BUSY, INPUT);
  // Sin MISO: por defecto seria el GPIO5, que aca es DC. El core lo avisa con un error inofensivo.
  SPI.begin(PIN_CLK, -1, PIN_DIN, -1);
}

bool show(const uint8_t *image) {
  bool ok = wake();
  if (ok) {
    send(0x10, image, SIZE);
    const uint32_t start = millis();
    send(0x12, {0x00});
    ok = waitIdle(45000);
    const uint32_t took = millis() - start;
    Serial.printf("Refresco: %lu ms\n", static_cast<unsigned long>(took));
    ok = ok && took > 1000;  // si termino enseguida, ignoro la orden
  }
  sleep();
  return ok;
}

}  // namespace epd
