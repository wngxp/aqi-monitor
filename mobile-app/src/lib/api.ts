import type { AirQualityReading } from "../types";

const API_BASE_URL = process.env.EXPO_PUBLIC_API_BASE_URL ?? "http://cortex:8000";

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
