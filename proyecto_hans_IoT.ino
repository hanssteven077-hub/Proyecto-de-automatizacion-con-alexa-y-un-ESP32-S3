#include <Arduino.h>
#include <WiFi.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include "ir_codes.h"
#include <SinricPro.h>
#include <SinricProTV.h>
#include <SinricProSpeaker.h>

// ==========================================
// CONFIGURACIÓN WiFi
// ==========================================
#define WIFI_SSID "Redmi 11 pro"
#define WIFI_PASS "Jose2008"

// ==========================================
// CONFIGURACIÓN SINRIC PRO
// ==========================================
#define APP_KEY     "daf319b4-038b-4be2-896e-7da20139642c"
#define APP_SECRET  "856c105a-08c4-4eea-bec9-94a6c7c0e536-617ae73f-6ce4-46ad-b9e6-01b0cabc83e3"

#define TV_ID       "6a0df88cbaa50bf9bf38b320"
#define SOUNDBAR_ID "6a18b4b3977a0619a74cde5b"

// ==========================================
// I¿'076543 .<// ==========================================
const uint16_t kIrLed = 15;
IRsend irsend(kIrLed);

// ==========================================
// FUNCIÓN PARA ENVIAR CÓDIGOS DEL TV (RAW)
// ==========================================
void sendTVCode(const uint16_t* rawArray, uint16_t length, const char* nombre) {
  for (int i = 0; i < 3; i++) {
    irsend.sendRaw(rawArray, length, 38);
    delay(100);
    Serial.printf("    Envío %d de 3\n", i+1);
  }
  Serial.printf("  ✅ TV: %s\n", nombre);
}

// ==========================================
// FUNCIÓN PARA ENVIAR CÓDIGOS SAMSUNG SOUNDBAR (SAMSUNG36)
// ==========================================
void sendSamsungCode(uint32_t code, const char* nombre) {
  for (int i = 0; i < 3; i++) {
    irsend.sendSamsung36(code);
    delay(100);
    Serial.printf("    Envío %d de 3\n", i+1);
  }
  Serial.printf("  ✅ Samsung Soundbar: %s\n", nombre);
}

// ==========================================
// FUNCIÓN PARA ENVIAR CÓDIGOS DEL PARLANTE (NEC)
// ==========================================
void sendSpeakerCode(uint32_t code, const char* nombre) {
  for (int i = 0; i < 3; i++) {
    irsend.sendNEC(code, 32);
    delay(100);
    Serial.printf("    Envío %d de 3\n", i+1);
  }
  Serial.printf("  ✅ Parlante: %s\n", nombre);
}

// ==========================================
// CALLBACKS TV
// ==========================================
bool onTVPowerState(const String &deviceId, bool &state) {
  Serial.printf("\n📺 Alexa: %s TV\n", state ? "ENCENDER" : "APAGAR");
  sendTVCode(DECO_POWER_RAW, sizeof(DECO_POWER_RAW) / sizeof(DECO_POWER_RAW[0]), "POWER");
  return true;
}

bool onTVAdjustVolume(const String &deviceId, int &volumeDelta, bool volumeDefault) {
  Serial.printf("\n📺 Alexa: %s volumen TV\n", volumeDelta > 0 ? "SUBIR" : "BAJAR");
  int steps = abs(volumeDelta);
  if (steps > 5) steps = 5;
  for (int i = 0; i < steps; i++) {
    if (volumeDelta > 0) {
      sendTVCode(DECO_VOL_UP_RAW, sizeof(DECO_VOL_UP_RAW) / sizeof(DECO_VOL_UP_RAW[0]), "VOL+");
    } else {
      sendTVCode(DECO_VOL_DOWN_RAW, sizeof(DECO_VOL_DOWN_RAW) / sizeof(DECO_VOL_DOWN_RAW[0]), "VOL-");
    }
    delay(200);
  }
  return true;
}

bool onTVMute(const String &deviceId, bool &mute) {
  Serial.printf("\n📺 Alexa: %s TV\n", mute ? "SILENCIAR" : "QUITAR SILENCIO");
  sendTVCode(DECO_MUTE_RAW, sizeof(DECO_MUTE_RAW) / sizeof(DECO_MUTE_RAW[0]), "MUTE");
  return true;
}

// ==========================================
// CALLBACKS SAMSUNG SOUNDBAR
// ==========================================
bool onSBPowerState(const String &deviceId, bool &state) {
  Serial.printf("\n🔊 Alexa: %s Samsung Soundbar\n", state ? "ENCENDER" : "APAGAR");
  sendSamsungCode(SAMSUNG_POWER, "POWER");
  return true;
}

int onSBSetVolume(const String &deviceId, int &volume) {
  Serial.printf("\n🔊 Alexa: establecer volumen Soundbar a %d\n", volume);
  static int currentVolume = 10;
  int diff = volume - currentVolume;
  if (diff > 0) {
    for (int i = 0; i < diff && i < 10; i++) {
      sendSamsungCode(SAMSUNG_VOL_UP, "VOL+");
      delay(150);
    }
  } else if (diff < 0) {
    for (int i = 0; i < -diff && i < 10; i++) {
      sendSamsungCode(SAMSUNG_VOL_DOWN, "VOL-");
      delay(150);
    }
  }
  currentVolume = volume;
  return currentVolume;
}

int onSBAdjustVolume(const String &deviceId, int &volumeDelta, bool volumeDefault) {
  Serial.printf("\n🔊 Alexa: %s volumen Soundbar\n", volumeDelta > 0 ? "SUBIR" : "BAJAR");
  int steps = abs(volumeDelta);
  if (steps > 5) steps = 5;
  for (int i = 0; i < steps; i++) {
    if (volumeDelta > 0) {
      sendSamsungCode(SAMSUNG_VOL_UP, "VOL+");
    } else {
      sendSamsungCode(SAMSUNG_VOL_DOWN, "VOL-");
    }
    delay(150);
  }
  return volumeDelta;
}

bool onSBMute(const String &deviceId, bool &mute) {
  Serial.printf("\n🔊 Alexa: %s Soundbar\n", mute ? "SILENCIAR" : "QUITAR SILENCIO");
  sendSamsungCode(SAMSUNG_MUTE, "MUTE");
  return true;
}

// ==========================================
// SETUP
// ==========================================
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  // Configurar LED IR (apagado al inicio)
  pinMode(kIrLed, OUTPUT);
  digitalWrite(kIrLed, LOW);
  
  Serial.println("\n╔════════════════════════════════════════╗");
  Serial.println("║   TV + SAMSUNG SOUNDBAR NW700       ║");
  Serial.println("║   Control por voz con Alexa          ║");
  Serial.println("╚════════════════════════════════════════╝\n");
  
  irsend.begin();
  Serial.println("✅ Emisor IR iniciado (GPIO15)\n");
  
  // WiFi
  Serial.print("📡 Conectando a WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ WiFi conectado!\n");
  
  // Configurar TV
  SinricProTV &tv = SinricPro[TV_ID];
  tv.onPowerState(onTVPowerState);
  tv.onAdjustVolume(onTVAdjustVolume);
  tv.onMute(onTVMute);
  
  // Configurar Samsung Soundbar
  SinricProSpeaker &sb = SinricPro[SOUNDBAR_ID];
  sb.onPowerState(onSBPowerState);
  sb.onSetVolume(onSBSetVolume);
  sb.onAdjustVolume(onSBAdjustVolume);
  sb.onMute(onSBMute);
  
  // Sinric Pro eventos
  SinricPro.onConnected([](){ Serial.println("✅ Conectado a Sinric Pro\n"); });
  SinricPro.onDisconnected([](){ Serial.println("❌ Desconectado de Sinric Pro"); });
  SinricPro.begin(APP_KEY, APP_SECRET);
  
  Serial.println("🎮 SISTEMA LISTO!");
  Serial.println("\n📺 COMANDOS TV:");
  Serial.println("  • 'Alexa, enciende la tele'");
  Serial.println("  • 'Alexa, sube el volumen'");
  Serial.println("  • 'Alexa, silencia la tele'");
  
  Serial.println("\n🔊 COMANDOS SAMSUNG SOUNDBAR:");
  Serial.println("  • 'Alexa, enciende la soundbar'");
  Serial.println("  • 'Alexa, sube el volumen de la soundbar'");
  Serial.println("  • 'Alexa, silencia la soundbar'");
  Serial.println("  • 'Alexa, pon volumen 30 en la soundbar'\n");
}

// ==========================================
// LOOP PRINCIPAL
// ==========================================
void loop() {
  SinricPro.handle();
  delay(10);
}
