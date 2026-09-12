from __future__ import annotations

import os
from contextlib import asynccontextmanager
from datetime import datetime, timezone
from typing import Any

from fastapi import FastAPI, HTTPException, Query, Request
from influxdb_client import InfluxDBClient, Point, WritePrecision
from influxdb_client.client.write_api import SYNCHRONOUS
from pydantic import BaseModel

FIELD_NAMES = [
    "temp_dht",
    "humidity_dht",
    "temp_bme",
    "humidity_bme",
    "pressure",
    "co2",
    "pm1",
    "pm25",
    "pm10",
]

INT_FIELDS = {"co2", "pm1", "pm25", "pm10"}


class Settings(BaseModel):
    influx_url: str
    influx_token: str
    influx_org: str
    influx_bucket: str = "aqi_monitor"
    influx_measurement: str = "air_quality"


class ReadingPayload(BaseModel):
    temp_dht: float
    humidity_dht: float
    temp_bme: float
    humidity_bme: float
    pressure: float
    co2: int
    pm1: int
    pm25: int
    pm10: int


class ReadingResponse(ReadingPayload):
    timestamp: datetime


def load_settings() -> Settings:
    missing = [
        name
        for name in ("INFLUX_URL", "INFLUX_TOKEN", "INFLUX_ORG")
        if not os.getenv(name)
    ]
    if missing:
        raise RuntimeError(
            "Missing required environment variables: " + ", ".join(sorted(missing))
        )

    return Settings(
        influx_url=os.environ["INFLUX_URL"],
        influx_token=os.environ["INFLUX_TOKEN"],
        influx_org=os.environ["INFLUX_ORG"],
        influx_bucket=os.getenv("INFLUX_BUCKET", "aqi_monitor"),
        influx_measurement=os.getenv("INFLUX_MEASUREMENT", "air_quality"),
    )


@asynccontextmanager
async def lifespan(app: FastAPI):
    settings = load_settings()
    client = InfluxDBClient(
        url=settings.influx_url,
        token=settings.influx_token,
        org=settings.influx_org,
    )

    app.state.settings = settings
    app.state.influx_client = client
    app.state.write_api = client.write_api(write_options=SYNCHRONOUS)
    app.state.query_api = client.query_api()

    try:
        yield
    finally:
        client.close()


app = FastAPI(title="AQI Monitor Backend", version="1.0.0", lifespan=lifespan)


def build_history_query(settings: Settings, hours: int) -> str:
    return f"""
from(bucket: "{settings.influx_bucket}")
  |> range(start: -{hours}h)
  |> filter(fn: (r) => r._measurement == "{settings.influx_measurement}")
  |> pivot(rowKey: ["_time"], columnKey: ["_field"], valueColumn: "_value")
  |> keep(columns: ["_time", {", ".join(f'"{name}"' for name in FIELD_NAMES)}])
  |> sort(columns: ["_time"])
""".strip()


def build_latest_query(settings: Settings) -> str:
    return f"""
from(bucket: "{settings.influx_bucket}")
  |> range(start: 0)
  |> filter(fn: (r) => r._measurement == "{settings.influx_measurement}")
  |> pivot(rowKey: ["_time"], columnKey: ["_field"], valueColumn: "_value")
  |> keep(columns: ["_time", {", ".join(f'"{name}"' for name in FIELD_NAMES)}])
  |> sort(columns: ["_time"], desc: true)
  |> limit(n: 1)
""".strip()


def record_to_response(record: Any) -> ReadingResponse:
    values = record.values
    payload: dict[str, Any] = {}

    for field in FIELD_NAMES:
        raw_value = values.get(field)
        if raw_value is None:
            raise HTTPException(
                status_code=500,
                detail=f"Incomplete reading returned from InfluxDB: missing {field}",
            )
        payload[field] = int(raw_value) if field in INT_FIELDS else float(raw_value)

    timestamp = values.get("_time")
    if timestamp is None:
        raise HTTPException(status_code=500, detail="Reading is missing a timestamp")

    return ReadingResponse(timestamp=timestamp, **payload)


@app.get("/")
async def healthcheck() -> dict[str, str]:
    return {"status": "ok"}


@app.post("/data", response_model=ReadingResponse, status_code=201)
async def ingest_reading(payload: ReadingPayload, request: Request) -> ReadingResponse:
    timestamp = datetime.now(timezone.utc)
    settings: Settings = request.app.state.settings

    point = (
        Point(settings.influx_measurement)
        .time(timestamp, WritePrecision.NS)
        .field("temp_dht", payload.temp_dht)
        .field("humidity_dht", payload.humidity_dht)
        .field("temp_bme", payload.temp_bme)
        .field("humidity_bme", payload.humidity_bme)
        .field("pressure", payload.pressure)
        .field("co2", payload.co2)
        .field("pm1", payload.pm1)
        .field("pm25", payload.pm25)
        .field("pm10", payload.pm10)
    )

    request.app.state.write_api.write(bucket=settings.influx_bucket, record=point)
    return ReadingResponse(timestamp=timestamp, **payload.model_dump())


@app.get("/latest", response_model=ReadingResponse)
async def latest_reading(request: Request) -> ReadingResponse:
    settings: Settings = request.app.state.settings
    tables = request.app.state.query_api.query(build_latest_query(settings))

    for table in tables:
        for record in table.records:
            return record_to_response(record)

    raise HTTPException(status_code=404, detail="No readings found")


@app.get("/history", response_model=list[ReadingResponse])
async def reading_history(
    request: Request,
    hours: int = Query(default=24, ge=1, le=24 * 365),
) -> list[ReadingResponse]:
    settings: Settings = request.app.state.settings
    tables = request.app.state.query_api.query(build_history_query(settings, hours))
    readings: list[ReadingResponse] = []

    for table in tables:
        for record in table.records:
            readings.append(record_to_response(record))

    return readings
