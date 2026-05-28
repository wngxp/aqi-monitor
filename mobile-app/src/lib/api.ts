import type { AirQualityReading, OutdoorSnapshot } from "../types";

const API_BASE_URL =
  process.env.EXPO_PUBLIC_API_BASE_URL ?? "http://10.24.31.48:8000";
const AQICN_CITY = process.env.EXPO_PUBLIC_AQICN_CITY ?? "shanghai";
const AQICN_TOKEN = process.env.EXPO_PUBLIC_AQICN_TOKEN;

type AqicnValue = {
  v?: unknown;
};

type AqicnPayload = {
  status?: string;
  data?: {
    aqi?: unknown;
    city?: {
      name?: string;
      url?: string;
    };
    dominentpol?: string;
    iaqi?: Record<string, AqicnValue>;
    time?: {
      iso?: string;
      s?: string;
    };
  };
};

export const outdoorApiConfigured = Boolean(AQICN_TOKEN);

async function fetchJson<T>(path: string): Promise<T> {
  const response = await fetch(`${API_BASE_URL}${path}`);

  if (!response.ok) {
    throw new Error(`API request failed with status ${response.status}.`);
  }

  return (await response.json()) as T;
}

export async function fetchLatestReading(): Promise<AirQualityReading> {
  return fetchJson<AirQualityReading>("/latest");
}

export async function fetchHistory(hours: number): Promise<AirQualityReading[]> {
  const readings = await fetchJson<AirQualityReading[]>(
    `/history?hours=${encodeURIComponent(hours)}`,
  );

  return readings
    .slice()
    .sort(
      (left, right) =>
        new Date(left.timestamp).getTime() - new Date(right.timestamp).getTime(),
    );
}

function toOptionalNumber(value: unknown): number | null {
  if (typeof value === "number" && Number.isFinite(value)) {
    return value;
  }

  if (typeof value === "string" && value.trim().length > 0) {
    const parsed = Number(value);

    if (Number.isFinite(parsed)) {
      return parsed;
    }
  }

  return null;
}

export async function fetchOutdoorSnapshot(): Promise<OutdoorSnapshot> {
  if (!AQICN_TOKEN) {
    throw new Error("AQICN token not configured.");
  }

  const response = await fetch(
    `https://api.waqi.info/feed/${encodeURIComponent(
      AQICN_CITY,
    )}/?token=${encodeURIComponent(AQICN_TOKEN)}`,
  );

  if (!response.ok) {
    throw new Error(`AQICN request failed with status ${response.status}.`);
  }

  const payload = (await response.json()) as AqicnPayload;

  if (payload.status !== "ok" || !payload.data) {
    throw new Error("AQICN did not return a valid outdoor feed.");
  }

  const iaqi = payload.data.iaqi ?? {};

  return {
    aqi: toOptionalNumber(payload.data.aqi),
    city: payload.data.city?.name ?? AQICN_CITY,
    dominantPollutant:
      typeof payload.data.dominentpol === "string"
        ? payload.data.dominentpol
        : null,
    humidity: toOptionalNumber(iaqi.h?.v),
    pm10: toOptionalNumber(iaqi.pm10?.v),
    pm25: toOptionalNumber(iaqi.pm25?.v),
    pressure: toOptionalNumber(iaqi.p?.v),
    temperature: toOptionalNumber(iaqi.t?.v),
    timestamp: payload.data.time?.iso ?? payload.data.time?.s ?? null,
    url: payload.data.city?.url ?? null,
    wind: toOptionalNumber(iaqi.w?.v),
  };
}
