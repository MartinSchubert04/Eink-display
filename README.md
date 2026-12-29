# Eink display

Web server en un ESP32-C3 SuperMini para mandar imágenes a una pantalla e-paper Waveshare de 4.2" (400 × 300, blanco y negro).

![Render de la caja](docs/caja.png)

## Uso

1. `pio run -t upload` (si el módulo es V1: `pio run -e v1 -t upload`).
2. Conectate a la red `Eink-display` y elegí tu WiFi.
3. Entrá a http://eink.local, elegí una imagen y enviala.

## Pinout

| Pantalla | ESP32-C3 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| DIN | GPIO6 |
| CLK | GPIO4 |
| CS | GPIO7 |
| DC | GPIO5 |
| RST | GPIO10 |
| BUSY | GPIO3 |

![Pines de la pantalla, vista de atrás](docs/pines-pantalla.jpg)

![Pines del ESP32-C3 SuperMini, vista de frente](docs/pines-c3.png)

Imágenes: [Waveshare](https://www.waveshare.com/4.2inch-e-paper-module.htm) y [ESPBoards](https://www.espboards.dev/esp32/esp32-c3-super-mini/).

## Caja

En `case/`: marco, soporte y tapa. Se imprimen sin soportes. Lleva 2 insertos M3 y 2 tornillos M3×8 fresados.
