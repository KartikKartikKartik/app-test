// Basic glove: the harder you move, the harder the motors buzz. No Wi-Fi, no app.
// ESP32 + MPU6050 + 2x DRV8833 + 4 coin motors (same wiring as the app firmware).
#include <Wire.h>

const uint8_t MPU = 0x68;
const uint8_t MP[4] = {25, 26, 27, 14};

// ---- tune these ----
const float    DEADBAND = 0.03;   // g of motion ignored (raise if motors self-trigger)
const float    FULL_G   = 1.0;    // g of motion that gives 100% strength
const uint16_t MIN_DUTY = 1000;   // coin motors need ~25% to start spinning (0-4095)
const uint16_t MAX_DUTY = 4095;
const float    ATTACK = 0.6, RELEASE = 0.08;   // how fast strength rises / falls
// --------------------

float base = 1, env = 0;
uint32_t nextT;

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
  float x = (int16_t)(b[0] << 8 | b[1]) / 8192.0, y = (int16_t)(b[2] << 8 | b[3]) / 8192.0, z = (int16_t)(b[4] << 8 | b[5]) / 8192.0;
  return sqrt(x * x + y * y + z * z);
}

void setup() {
  Serial.begin(115200);
  motorsInit(); motorsWrite(0);
  Wire.begin(21, 22); Wire.setClock(400000);
  wr(0x6B, 0x00);   // wake
  wr(0x1C, 0x08);   // +/-4 g
  wr(0x1A, 0x03);   // low-pass ~44 Hz
  nextT = micros();
}

void loop() {
  if ((int32_t)(micros() - nextT) < 0) return;
  nextT += 10000;                                  // 100 Hz

  float m = magMPU();
  base += 0.02 * (m - base);                       // slow baseline = gravity
  float dyn = fabs(m - base);                      // how hard the hand is moving, in g
  env += (dyn > env ? ATTACK : RELEASE) * (dyn - env);

  uint16_t duty = 0;
  if (env > DEADBAND) {
    float k = (env - DEADBAND) / (FULL_G - DEADBAND);
    if (k > 1) k = 1;
    duty = MIN_DUTY + (uint16_t)(k * (MAX_DUTY - MIN_DUTY));
  }
  motorsWrite(duty);

  static uint8_t c; if (++c >= 10) { c = 0; Serial.printf("motion %.3f g  duty %u\n", env, duty); }
}
