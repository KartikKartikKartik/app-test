# Steady: haptic glove

A glove that feels hand movement and answers with vibration, plus an Android app to monitor and tune it.

```
steady-glove/
├── app/                  the Android app (HTML/CSS/JS wrapped by Capacitor)
│   ├── www/index.html      the whole app: Home, Live, Calibrate, Dev (PIN 160)
│   ├── capacitor.config.json
│   └── package.json
├── main/                 code that runs on the ESP32 glove
│   ├── glove_app/          firmware that talks to the app  <- use this one
│   ├── glove_basic/        standalone: harder movement = stronger vibration
│   ├── glove_pca9685/      old version (ADXL345 + PCA9685), kept for reference
│   └── tools/mock_glove.py fake glove for testing the app with no hardware
├── docs/
│   ├── WIRING.md           every wire, one by one
│   ├── INSTALL_APP.md      get the app onto your Android phone
│   └── CONNECT.md          flash the glove and pair it with the app
└── .github/workflows/    builds the APK in the cloud
```

## Quick path
1. Wire the glove: `docs/WIRING.md`
2. Install the app: `docs/INSTALL_APP.md`
3. Flash `main/glove_app` and pair: `docs/CONNECT.md`

Hardware: ESP32, MPU6050, 2x DRV8833, buck converter, 4 coin motors.
Research prototype, not a medical device.
