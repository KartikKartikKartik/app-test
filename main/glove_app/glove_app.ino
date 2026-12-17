// Steady glove firmware, v2 hardware: ESP32 + MPU6050 + 2x DRV8833 + 4 coin motors.
// Works with the Steady app (WebSocket gateway, pairing mode, cfg, pulse, telemetry).
// Libraries: "WebSockets" by Markus Sattler, "ArduinoJson" v7.
#include <WiFi.h>
#include <Wire.h>
#include <ESPmDNS.h>
#include <WebSocketsServer.h>
#include <ArduinoJson.h>

const uint8_t MPU = 0x68;
const uint8_t MP[4] = {25, 26, 27, 14};     // DRV8833 AIN1/BIN1 of board 1, then board 2

WebSocketsServer ws(81);
String pairCode, token;
bool pairing = true;

float th = 0.05; int fmin_ = 3, fmax_ = 12;
uint16_t duty = 3000, onMs = 150, offMs = 100, sessMs = 2000;   // duty 0-4095

float bm = 1, sumM = 0, hpM = 0;
int n = -50, zc = 0, lastSign = 0, tick = 0;
uint32_t nextT, restUntil = 0, stimEnd = 0, phaseT = 0, pulseEnd = 0;
bool stimming = false, motorOn = false;

void motorsInit() {
  for (int i = 0; i < 4; i++) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttach(MP[i], 16000, 12);
#else
    ledcSetup(i, 16000, 12); ledcAttachPin(MP[i], i);
#endif
  }
}
void motorsWrite(uint16_t d) {
  for (int i = 0; i < 4; i++) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcWrite(MP[i], d);
#else
    ledcWrite(i, d);
#endif
  }
}

void wr(uint8_t r, uint8_t v) { Wire.beginTransmission(MPU); Wire.write(r); Wire.write(v); Wire.endTransmission(); }
float magMPU() {
  Wire.beginTransmission(MPU); Wire.write(0x3B); Wire.endTransmission(false);
  Wire.requestFrom(MPU, (uint8_t)6);
  uint8_t b[6]; for (int i = 0; i < 6; i++) b[i] = Wire.read();
  float x = (int16_t)(b[0] << 8 | b[1]) / 16384.0, y = (int16_t)(b[2] << 8 | b[3]) / 16384.0, z = (int16_t)(b[4] << 8 | b[5]) / 16384.0;
  return sqrt(x * x + y * y + z * z);
}

void resetWin() { n = -50; sumM = 0; zc = 0; lastSign = 0; }
void startStim(uint32_t ms) { stimming = true; stimEnd = millis() + ms; phaseT = 0; }

void haptics() {
  uint32_t now = millis();
  if (pulseEnd) {
    if (now > pulseEnd) { pulseEnd = 0; motorOn = false; motorsWrite(0); }
    else if (!motorOn)  { motorOn = true; motorsWrite(duty); }
    return;
  }
  if (!stimming) return;
  if (now >= stimEnd) { stimming = false; motorOn = false; motorsWrite(0); restUntil = now + 1000; resetWin(); return; }
  if (now >= phaseT) { motorOn = !motorOn; motorsWrite(motorOn ? duty : 0); phaseT = now + (motorOn ? onMs : offMs); }
}

void onEvt(uint8_t c, WStype_t type, uint8_t *p, size_t len) {
  if (type != WStype_TEXT) return;
  JsonDocument d; if (deserializeJson(d, p, len)) return;
  String t = d["t"] | "";
  if (t == "pair") {
    String code = d["code"] | "";
    if (pairing && code == pairCode) {
      token = String(esp_random(), HEX); pairing = false;
      ws.sendTXT(c, "{\"t\":\"paired\",\"name\":\"Glove-A1\",\"token\":\"" + token + "\"}");
    } else ws.sendTXT(c, "{\"t\":\"err\",\"msg\":\"bad code or pairing closed\"}");
  } else if (t == "hello") {
    String tk = d["token"] | "";
    if (token.length() && tk == token) ws.sendTXT(c, "{\"t\":\"paired\",\"name\":\"Glove-A1\"}");
    else ws.sendTXT(c, "{\"t\":\"err\",\"msg\":\"unknown token, pair again\"}");
  } else if (t == "cfg") {
    th = d["th"] | th; fmin_ = d["fmin"] | fmin_; fmax_ = d["fmax"] | fmax_;
    duty = d["duty"] | duty; onMs = d["on"] | onMs; offMs = d["off"] | offMs; sessMs = d["sess"] | sessMs;
  } else if (t == "pulse") {
    pulseEnd = millis() + (uint32_t)(d["ms"] | 500);
  }
}

void setup() {
  Serial.begin(115200);
  motorsInit(); motorsWrite(0);
  Wire.begin(21, 22); Wire.setClock(400000);
  wr(0x6B, 0x00);   // wake
  wr(0x1C, 0x00);   // +/-2 g
  wr(0x1A, 0x03);   // low-pass ~44 Hz: tames motor buzz

  WiFi.softAP("Glove-A1", "steadyglove");          // phone joins this; glove IP 192.168.4.1
  MDNS.begin("glove");
  pairCode = String(esp_random() % 900000 + 100000);
  Serial.println("Pair code (valid 120 s): " + pairCode);
  ws.begin(); ws.onEvent(onEvt);
  nextT = micros();
}

void loop() {
  ws.loop(); haptics();
  if (pairing && millis() > 120000) { pairing = false; Serial.println("Pairing closed"); }
  if ((int32_t)(micros() - nextT) < 0) return;
  nextT += 10000;                                  // 100 Hz

  float m = magMPU();
  bm += 0.05 * (m - bm);
  hpM = m - bm;
  if ((++tick & 1) == 0 && ws.connectedClients() > 0) {   // 50 Hz telemetry ("a" unused: no ADXL)
    char b[96]; snprintf(b, 96, "{\"t\":\"tel\",\"m\":%.4f,\"a\":0,\"stim\":%d}", hpM, stimming ? 1 : 0);
    ws.broadcastTXT(b);
  }
  if (stimming || pulseEnd || millis() < restUntil) { resetWin(); return; }   // ignore motor vibration

  if (n >= 0) {
    sumM += hpM * hpM;
    if (hpM > 0.01 && lastSign <= 0) { zc++; lastSign = 1; }
    else if (hpM < -0.01) lastSign = -1;
  }
  if (++n < 100) return;
  float rm = sqrt(sumM / 100);
  bool tremor = rm > th && zc >= fmin_ && zc <= fmax_;
  sumM = 0; zc = 0; n = 0;
  if (tremor) startStim(sessMs);
}
