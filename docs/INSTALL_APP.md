# Install the app on Android

The app is in `app/`. Pick ONE way.

## Option A: build the APK in the cloud (easiest, no Android Studio)
1. Make a free GitHub account and create a new empty repository.
2. Upload this whole folder to it (or `git push` it) on the `main` branch.
3. Open the repo's **Actions** tab, choose **Build Android APK**, press **Run workflow**. It takes about 5 to 10 minutes.
4. Open the finished run, scroll to **Artifacts**, download `steady-debug-apk`, unzip it.
5. Copy `app-debug.apk` to your phone (USB, Drive, or message it to yourself).
6. Tap the file. If Android blocks it, allow **Install unknown apps** for the app you opened it from, then install.

## Option B: build on your computer
Needs Node 20, JDK 17 and the Android SDK.
```
cd app
npm install
npx cap add android
npm run apk
```
The APK appears at `app/android/app/build/outputs/apk/debug/app-debug.apk`.

## Option C: just look at it in a browser (no glove, demo data)
```
cd app
npm run preview
```
Open the address it prints.

## Using the app
- Tabs: Home, Live, Calibrate, Dev.
- Dev is locked. PIN: **160**. To change it, edit `DEV_PIN` near the end of `app/www/index.html` (it is a simple lock, not real security).
