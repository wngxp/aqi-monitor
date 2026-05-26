# AQI Monitor Backend

This repository now includes a FastAPI backend that accepts air-quality readings,
stores them in InfluxDB, and serves the latest reading plus historical data.

## API

- `POST /data`
- `GET /latest`
- `GET /history?hours=24`

## Payload Schema

```json
{
  "temp_dht": 24.3,
  "humidity_dht": 55.1,
  "temp_bme": 24.7,
  "humidity_bme": 53.9,
  "pressure": 1008.6,
  "co2": 642,
  "pm1": 4,
  "pm25": 7,
  "pm10": 11
}
```

## Local Run

1. Create a virtual environment.
2. Install `requirements.txt`.
3. Export the variables from `deploy/aqi-monitor.env.example`.
4. Run `uvicorn backend.app:app --host 0.0.0.0 --port 8000`.
