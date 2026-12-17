// Steady glove firmware: ESP32 + MPU6050 + ADXL345 + PCA9685 (open-drain) + ERM motor.
// Libraries: WebSockets (links2004), ArduinoJson 7.
// Wiring: SDA=21, SCL=22; motor + to 3V3, motor - to PCA9685 ch0-2 tied; 1N5819 across motor (cathode to 3V3).
#include <WiFi.h>
#include <Wire.h>
#include <ESPmDNS.h>
#include <WebSocketsServer.h>
#include <ArduinoJson.h>

const uint8_t ADXL = 0x53, MPU = 0x68, PCA = 0x40;
WebSocketsServer ws(81);
String pairCode, token;
bool pairing = true;

float th = 0.05; int fmin_ = 3, fmax_ = 12;
uint16_t duty = 3000, onMs = 150, offMs = 100, sessMs = 2000;

float bm = 1, ba = 1, sumM = 0, sumA = 0, hpM = 0, hpA = 0;
int n = -50, zc = 0, lastSign = 0, tick = 0;
uint32_t nextT, restUntil = 0, stimEnd = 0, phaseT = 0, pulseEnd = 0;
bool stimming = false, motorOn = false;

void wr(uint8_t a, uint8_t r, uint8_t v) { Wire.beginTransmission(a); Wire.write(r); Wire.write(v); Wire.endTransmission(); }
void rd(uint8_t a, uint8_t r, uint8_t *b, uint8_t c) {
  Wire.beginTransmission(a); Wire.write(r); Wire.endTransmission(false);
  Wire.requestFrom(a, c); for (uint8_t i = 0; i < c; i++) b[i] = Wire.read();
}
void setAll(uint16_t d) {
  Wire.beginTransmission(PCA); Wire.write(0xFA);
  if (d == 0)          { Wire.write((uint8_t)0); Wire.write((uint8_t)0); Wire.write((uint8_t)0); Wire.write((uint8_t)0x10); }
  else if (d >= 4095)  { Wire.write((uint8_t)0); Wire.write((uint8_t)0x10); Wire.write((uint8_t)0); Wire.write((uint8_t)0); }
  else                 { Wire.write((uint8_t)0); Wire.write((uint8_t)0); Wire.write(d & 0xFF); Wire.write(d >> 8); }
  Wire.endTransmission();
}
float magADXL() { uint8_t b[6]; rd(ADXL, 0x32, b, 6);
  float x = (int16_t)(b[1] << 8 | b[0]) / 256.0, y = (int16_t)(b[3] << 8 | b[2]) / 256.0, z = (int16_t)(b[5] << 8 | b[4]) / 256.0;
  return sqrt(x * x + y * y + z * z); }
float magMPU() { uint8_t b[6]; rd(MPU, 0x3B, b, 6);
  float x = (int16_t)(b[0] << 8 | b[1]) / 16384.0, y = (int16_t)(b[2] << 8 | b[3]) / 16384.0, z = (int16_t)(b[4] << 8 | b[5]) / 16384.0;
  return sqrt(x * x + y * y + z * z); }

void resetWin() { n = -50; sumM = sumA = 0; zc = 0; lastSign = 0; }
void startStim(uint32_t ms) { stimming = true; stimEnd = millis() + ms; phaseT = 0; }

void haptics() {
  uint32_t now = millis();
  if (pulseEnd) {
    if (now > pulseEnd) { pulseEnd = 0; motorOn = false; setAll(0); }
    else if (!motorOn)  { motorOn = true; setAll(duty); }
    return;
  }
  if (!stimming) return;
  if (now >= stimEnd) { stimming = false; motorOn = false; setAll(0); restUntil = now + 1000; resetWin(); return; }
  if (now >= phaseT) { motorOn = !motorOn; setAll(motorOn ? duty : 0); phaseT = now + (motorOn ? onMs : offMs); }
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
  Wire.begin(21, 22); Wire.setClock(400000);
  wr(ADXL, 0x2D, 0x08); wr(ADXL, 0x31, 0x08); wr(ADXL, 0x2C, 0x0A);
  wr(MPU, 0x6B, 0x00);  wr(MPU, 0x1C, 0x00);
  wr(PCA, 0x00, 0x10); wr(PCA, 0xFE, 5); wr(PCA, 0x01, 0x00); wr(PCA, 0x00, 0x20); delay(5); setAll(0);

  WiFi.softAP("Glove-A1", "steadyglove");          // phone joins this; glove IP is 192.168.4.1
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

  float m = magMPU(), a = magADXL();
  bm += 0.05 * (m - bm); ba += 0.05 * (a - ba);
  hpM = m - bm; hpA = a - ba;
  if ((++tick & 1) == 0 && ws.connectedClients() > 0) {   // 50 Hz telemetry
    char b[96]; snprintf(b, 96, "{\"t\":\"tel\",\"m\":%.4f,\"a\":%.4f,\"stim\":%d}", hpM, hpA, stimming ? 1 : 0);
    ws.broadcastTXT(b);
  }
  if (stimming || pulseEnd || millis() < restUntil) { resetWin(); return; }   // ignore motor vibration

  if (n >= 0) {
    sumM += hpM * hpM; sumA += hpA * hpA;
    if (hpM > 0.01 && lastSign <= 0) { zc++; lastSign = 1; }
    else if (hpM < -0.01) lastSign = -1;
  }
  if (++n < 100) return;
  float rm = sqrt(sumM / 100), ra = sqrt(sumA / 100);
  bool tremor = rm > th && ra > th && zc >= fmin_ && zc <= fmax_;
  sumM = sumA = 0; zc = 0; n = 0;
  if (tremor) startStim(sessMs);
}
