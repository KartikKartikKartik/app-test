# Flash the glove and connect the app

## 1. Flash the glove (Arduino IDE)
1. Install Arduino IDE 2, then in Boards Manager install **esp32 by Espressif**.
2. Library Manager: install **WebSockets** (Markus Sattler) and **ArduinoJson** (version 7).
3. Open `main/glove_app/glove_app.ino`. Board: **ESP32 Dev Module**. Pick your USB port.
4. Upload. Open Serial Monitor at **115200** baud and press the ESP32 EN/reset button.
5. It prints `Pair code (valid 120 s): 123456` (your number will differ). Keep this open.

## 2. Join the glove's Wi-Fi
On the phone: Settings > Wi-Fi > **Glove-A1**, password **steadyglove**.
If Android says "no internet, switch network", choose **Stay connected**, and turn **mobile data off** while pairing.

## 3. Pair in the app
1. Open Steady, tap **Dev**, type PIN **160**.
2. Connect tab: Connection = **Glove over Wi-Fi (WebSocket)**.
3. Address **192.168.4.1**, Port **81**, Pairing code = the number from Serial.
4. Tap **Pair glove**. The top pill turns teal and says "Paired: Glove-A1".
5. Open **Live**: the label says "Live from glove". Shake your hand to see the waveform move.

## 4. Tune it
Calibrate tab: rest your hand and tap **Capture baseline**, adjust sliders, tap **Send to glove**, then **Save**.

## Not working?
| Problem | Fix |
|---------|-----|
| "Bad code or pairing closed" | The code lasts 120 s after boot. Press reset on the ESP32 and use the new code. |
| Cannot reach the glove | Check you are on Glove-A1, mobile data is off, address is 192.168.4.1. |
| Paired, then lost after glove reboot | The glove forgets pairing on reboot. Pair again with the new code. |
| Motors do nothing | Recheck docs/WIRING.md steps 4 and 5, and the buck at 3.5 V. |
| Motors trigger by themselves | Raise the threshold in Calibrate, or move the sensor away from the motors. |
| No app, just want to try motors | Flash `main/glove_basic` instead (no Wi-Fi needed). |

## Test without hardware
`pip install websockets`, then `python main/tools/mock_glove.py`. In the app use the PC's IP, port 81, code 123456.
