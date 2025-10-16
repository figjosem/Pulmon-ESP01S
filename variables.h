#ifndef VARIABLES_H
#define VARIABLES_H

#include <Arduino.h>

// Definiciones de Pines para ESP-01S
const int LED_PIN = 2; // GPIO2 (Lo usaremos temporalmente para indicar el estado)

// Información almacenada en EEPROM (Adaptamos la estructura ReinicioInfo)
struct ReinicioInfo {
  unsigned long timestamp; // Momento del último reinicio
  uint8_t count;           // Contador de reinicios rápidos
};

struct ConfigWiFi {
  char ssid[32];
  char password[64];
};

// Direcciones de memoria EEPROM
const int REINICIO_INFO_ADDR = 0;
const int CONFIG_WIFI_ADDR = sizeof(ReinicioInfo);

// Variables globales de estado
extern bool modoConfiguracion;


#endif
