#pragma once
#include <Arduino.h>

// Waveshare 4.2" e-Paper Module (G): 400 x 300, negro, blanco, amarillo y rojo.
namespace epd {

constexpr int WIDTH = 400, HEIGHT = 300;
constexpr size_t SIZE = WIDTH / 4 * HEIGHT;  // 2 bits por pixel, por filas, los mas altos a la izquierda
enum Color : uint8_t { BLACK, WHITE, YELLOW, RED };

void begin();
// Dibuja y deja el panel dormido: la imagen queda. Tarda unos 20 s; false si el panel no respondio.
bool show(const uint8_t *image);

}  // namespace epd
