#pragma once

// Copiar como include/sentinel_config.h, completar y sumarlo al .gitignore. Los datos los da
// Sentinel en Settings > Hosts > Agregar placa. La red tiene que ser de 2.4 GHz.
#define SENTINEL_WIFI_SSID "tu-red"
#define SENTINEL_WIFI_PASSWORD "tu-clave"
#define SENTINEL_URL "http://192.0.2.10:8790"  // la direccion para las placas, en la LAN
#define SENTINEL_TOKEN "snt_..."

// Solo para `pio run -t ota`: por donde entras vos a Sentinel, y el id de esta placa.
#define SENTINEL_UPLOAD_URL "http://server.example.ts.net:8787"
#define SENTINEL_ID "eink"
