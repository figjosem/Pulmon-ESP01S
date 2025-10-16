#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <EEPROM.h>
#include "variables.h"

// Variables globales
ReinicioInfo reinicioInfo;
ConfigWiFi configWifi;
bool modoConfiguracion = false;
ESP8266WebServer server(80);

// Declaración de funciones
void cargarEEPROM();
void guardarEEPROM();
void iniciarModoConfig();
void handleRoot();
void handleGuardarWiFi();

// =========================================================
// === EEPROM FUNCTIONS ===
// =========================================================

void cargarEEPROM() {
  EEPROM.get(REINICIO_INFO_ADDR, reinicioInfo);
  EEPROM.get(CONFIG_WIFI_ADDR, configWifi);

  // Comprobación básica de integridad
  if (reinicioInfo.timestamp == 0xFFFFFFFF) { 
    reinicioInfo.timestamp = 0;
    reinicioInfo.count = 0;
  }
  Serial.printf("Cargado: Reinicios=%d, SSID=%s\n", reinicioInfo.count, configWifi.ssid);
}

void guardarEEPROM() {
  EEPROM.put(REINICIO_INFO_ADDR, reinicioInfo);
  EEPROM.put(CONFIG_WIFI_ADDR, configWifi);
  EEPROM.commit();
}

// =========================================================
// === MODO AP (Configuración) ===
// =========================================================

void iniciarModoConfig() {
  Serial.println("INICIANDO MODO CONFIGURACIÓN (AP)");
  
  // 1. Configurar y levantar el AP
  WiFi.mode(WIFI_AP);
  WiFi.softAP("ESP-01S_Config", "12345678"); // SSID y Pass del AP
  IPAddress apIP = WiFi.softAPIP();
  Serial.print("AP IP: ");
  Serial.println(apIP);

  // 2. Configurar el servidor web (usamos las mismas funciones del código original)
  server.on("/", handleRoot);
  server.on("/guardar", HTTP_POST, handleGuardarWiFi);
  server.begin();
  Serial.println("Servidor web iniciado en puerto 80.");

  // LED ON para indicar Modo Configuración
  digitalWrite(LED_PIN, LOW); 
}

// =========================================================
// === MANEJADORES WEB ===
// =========================================================

void handleRoot() {
  String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1'><title>ESP-01S Config</title>";
  html += "<style>body{font-family:Arial;} input[type=text],input[type=password]{width:100%;padding:10px;margin:5px 0 10px 0;display:inline-block;border:1px solid #ccc;border-radius:4px;box-sizing:border-box;} button{background-color:#4CAF50;color:white;padding:14px 20px;margin:8px 0;border:none;border-radius:4px;cursor:pointer;width:100%;} button:hover{background-color:#45a049;}</style>";
  html += "</head><body><h1>Configuraci&oacute;n WiFi</h1><form action='/guardar' method='post'>";
  html += "SSID: <input type='text' name='ssid' value='" + String(configWifi.ssid) + "'><br>";
  html += "Password: <input type='password' name='pass'><br>";
  html += "<button type='submit'>Guardar y Reiniciar</button>";
  html += "</form></body></html>";
  server.send(200, "text/html", html);
}

void handleGuardarWiFi() {
  if (server.hasArg("ssid") && server.hasArg("pass")) {
    String newSsid = server.arg("ssid");
    String newPass = server.arg("pass");
    
    // Guardar nuevas credenciales en la estructura y EEPROM
    strncpy(configWifi.ssid, newSsid.c_str(), sizeof(configWifi.ssid));
    strncpy(configWifi.password, newPass.c_str(), sizeof(configWifi.password));
    
    // Limpiar el contador de reinicios
    reinicioInfo.count = 0;
    
    guardarEEPROM();
    
    Serial.println("Credenciales guardadas. Reiniciando...");
    
    server.send(200, "text/plain", "Configuración guardada. Reiniciando...");
    delay(1000);
    ESP.restart();
  } else {
    server.send(400, "text/plain", "Faltan parámetros.");
  }
}

// =========================================================
// === SETUP & LOOP ===
// =========================================================

void setup() {
  // Inicialización de pines y Serial
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH); // LED OFF (estado seguro)
  Serial.begin(115200);
  
  EEPROM.begin(512);
  cargarEEPROM(); // Cargar la información de reinicio y WiFi
  
  // === Lógica de detección de doble reset ===
  unsigned long tiempoActual = millis();

  if (tiempoActual - reinicioInfo.timestamp < 5000) { // 5 segundos
    reinicioInfo.count++;
  } else {
    reinicioInfo.count = 1;
  }
  reinicioInfo.timestamp = tiempoActual;
  
  // Guardamos la info de reinicio (temporalmente)
  EEPROM.put(REINICIO_INFO_ADDR, reinicioInfo);
  EEPROM.commit();
  
  Serial.printf("Contador de reinicios: %d\n", reinicioInfo.count);

  // Condición para entrar en Modo Configuración
  if (reinicioInfo.count >= 2) {
    Serial.println("DOBLE RESET DETECTADO. Entrando en Modo Configuración.");
    modoConfiguracion = true;
    
    // Limpiar el contador para que no vuelva a entrar en el siguiente arranque
    reinicioInfo.count = 0;
    EEPROM.put(REINICIO_INFO_ADDR, reinicioInfo);
    EEPROM.commit();
    
    iniciarModoConfig();
  } else {
    Serial.println("MODO NORMAL (Continuar con la lógica de conexión WiFi/ESP-NOW...)");
    digitalWrite(LED_PIN, HIGH); // Asegurar que el LED esté apagado
    // Aquí iría la lógica de inicio de HX711, ESP-NOW, o conexión WiFi STA
    // Por ahora, solo indicamos que está en modo normal con un parpadeo.
    digitalWrite(LED_PIN, LOW); // LED ON
    delay(100);
    digitalWrite(LED_PIN, HIGH); // LED OFF
  }
}

void loop() {
  if (modoConfiguracion) {
    // Si estamos en modo AP, atender las peticiones del servidor web
    server.handleClient();
  } else {
    // Si estamos en modo Normal, podemos hacer que el LED parpadee lentamente
    // (O aquí iría el resto de la lógica de ESP-NOW y HX711)
    digitalWrite(LED_PIN, LOW);
    delay(100);
    digitalWrite(LED_PIN, HIGH);
    delay(2000); // Parpadeo lento para indicar el modo normal
  }
}
