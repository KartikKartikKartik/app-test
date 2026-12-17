# Fake glove for testing the app without hardware.
# pip install websockets ; python tools/mock_glove.py
# In the app: Dev > Connect > Glove over Wi-Fi, address = this PC's IP, port 81, code 123456
import asyncio, json, math, time, websockets
CODE = "123456"

async def handle(ws):
    async for raw in ws:
        m = json.loads(raw)
        if m["t"] == "pair" and m["code"] == CODE:
            await ws.send(json.dumps({"t": "paired", "name": "MockGlove", "token": "abc"}))
            t0 = time.time()
            while True:
                t = time.time() - t0
                amp = 0.1 if int(t) % 20 > 10 else 0.005
                await ws.send(json.dumps({"t": "tel",
                    "m": amp * math.sin(6 * math.pi * t),
                    "a": amp * 0.8 * math.sin(6 * math.pi * t + 0.6),
                    "stim": 0}))
                await asyncio.sleep(0.02)
        elif m["t"] == "hello" and m.get("token") == "abc":
            await ws.send(json.dumps({"t": "paired", "name": "MockGlove"}))

async def main():
    async with websockets.serve(handle, "0.0.0.0", 81):
        print("Mock glove on port 81, code", CODE)
        await asyncio.Future()
asyncio.run(main())
