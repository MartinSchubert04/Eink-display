# Eink display

Web server en un ESP32-C3 SuperMini para mandar imágenes a una pantalla e-paper Waveshare de 4.2" (G): 400 × 300, negro, blanco, amarillo y rojo.

![Render de la caja](docs/caja.png)

## Uso

1. Copiá `include/sentinel_config.example.h` como `include/sentinel_config.h` y poné tu red y clave.
2. `pio run -t upload`, con la placa por USB.
3. Entrá a http://eink.local (o a la IP que muestra la pantalla), elegí una imagen y enviala. Tarda unos 20 segundos en dibujarse.
4. Con “Guardar en la lista” quedan en la placa (unas 40) y rotan solas: cada tantas horas, una vez por día o con un cron propio.

## Actualizar por WiFi

Si usás [Sentinel](https://github.com/MartinSchubert04/Sentinel), completá también los datos que da al agregar la placa. Después alcanza con `pio run -t ota`, y desde ahí se ven su estado y sus logs. Las imágenes guardadas no se tocan. La conexión la hace [Sentinel-ESP](https://github.com/MartinSchubert04/Sentinel-ESP).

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
