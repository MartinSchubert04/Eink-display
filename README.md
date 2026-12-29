# Eink display

Web server en un ESP32-C3 SuperMini para mandar imágenes a una pantalla e-paper Waveshare de 4.2" (400 × 300, blanco y negro).

![Render de la caja](docs/caja.png)

## Uso

1. `pio run -t upload` (si el módulo es V1: `pio run -e v1 -t upload`).
2. Conectate a la red `Eink-display` y elegí tu WiFi.
3. Entrá a http://eink.local, elegí una imagen y enviala.

## Pinout

| Pantalla | Cable | ESP32-C3 |
|---|---|---|
| VCC | rojo | 3V3 |
| GND | negro | GND |
| DIN | azul | GPIO6 |
| CLK | amarillo | GPIO4 |
| CS | naranja | GPIO7 |
| DC | verde | GPIO5 |
| RST | blanco | GPIO10 |
| BUSY | violeta | GPIO3 |

## Caja

En `case/`: marco, soporte y tapa. Se imprimen sin soportes. Lleva 2 insertos M3 y 2 tornillos M3×8 fresados.
