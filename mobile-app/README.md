# AQI Monitor iOS App

Expo + React Native frontend for the AQI monitor backend.

## Features

- Home screen for the latest readings from the FastAPI backend
- History screen with line charts for the last 24 hours
- Auto-refresh every 30 seconds
- Threshold coloring for PM2.5 and CO2
- iOS-friendly config for loading local-network HTTP data

## API Base URL

The app uses `EXPO_PUBLIC_API_BASE_URL` and defaults to:

```bash
http://cortex:8000
```

Create a `.env` file from `.env.example` if you want to override it:

```bash
cp .env.example .env
```

If your iPhone cannot resolve `cortex`, use the server IP instead:

```bash
EXPO_PUBLIC_API_BASE_URL=http://10.24.31.48:8000
```

## Run

Install dependencies with your preferred package manager, then start Expo:

```bash
npm install
npm run ios
```

## Build

This folder also includes a minimal `eas.json` for Expo Application Services builds.
