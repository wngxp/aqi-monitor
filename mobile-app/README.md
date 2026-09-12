# AQI Monitor iOS App

Expo + React Native frontend for the AQI monitor backend.

## Features

- Home screen for the latest readings from the FastAPI backend
- Tap PM2.5 and CO2 cards to expand their threshold bands and explanations
- Shanghai outdoor snapshot from AQICN for AQI, PM, temperature, humidity, pressure, and wind
- History screen with interactive line charts
- Range toggles for `1 min`, `1 hour`, `24 hours`, and `7 days`
- Press-and-hold inspection with exact values and timestamps
- Labeled time and value axes on every history chart
- Auto-refresh every 30 seconds
- Threshold coloring for PM2.5 and CO2
- iOS-friendly config for loading local-network HTTP data

## SDK Baseline

- Expo SDK 54
- React Native 0.81
- React 19.1.0

## API Base URL

The app uses `EXPO_PUBLIC_API_BASE_URL` and defaults to:

```bash
http://10.24.31.48:8000
```

Create a `.env` file from `.env.example` if you want to override it:

```bash
cp .env.example .env
```

To enable the outdoor comparison card, add your AQICN config:

```bash
EXPO_PUBLIC_AQICN_CITY=shanghai
EXPO_PUBLIC_AQICN_TOKEN=your_aqicn_token_here
```

Because this is an `EXPO_PUBLIC_*` variable, Expo bundles it into the client app. That is convenient for private Expo Go use on your own phone, but if you ever publish the app more broadly, move the AQICN token behind the FastAPI backend instead.

If you want to use the hostname instead of the IP, you can change it to:

```bash
EXPO_PUBLIC_API_BASE_URL=http://cortex:8000
```

## Expo Go Note

As of May 4, 2026, Expo's official changelog says Expo Go for SDK 55 was still waiting for Apple App Store approval, and Expo Go for SDK 54 would continue to be available on the App Store in the meantime. This project is set to SDK 54 to match the current App Store Expo Go line on iPhone.

## Run

Install dependencies with your preferred package manager, then start Expo:

```bash
npm install
npm run ios
```

If you previously installed dependencies for another SDK version, remove the old install first and then reinstall:

```bash
rm -rf node_modules package-lock.json
npm install
```

If Expo Go still says the project needs a newer version after reinstalling, try this exact reset sequence:

```bash
rm -rf node_modules .expo
npm install
npx expo start --clear
```

Then force-quit Expo Go on the phone and scan the QR code again.

If it still fails after that, check the iPhone's iOS version. Expo SDK 54 requires iOS 15.1 or newer.

## Build

This folder also includes a minimal `eas.json` for Expo Application Services builds.
