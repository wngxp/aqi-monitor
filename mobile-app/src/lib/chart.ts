import type { AirQualityReading } from "../types";

export type HistoryRangeKey = "1m" | "1h" | "24h" | "7d";

type HistoryRangePreset = {
  description: string;
  filterMs: number;
  key: HistoryRangeKey;
  label: string;
  queryHours: number;
  sampleCount: number;
};

export const HISTORY_RANGE_PRESETS: HistoryRangePreset[] = [
  {
    description: "Last minute",
    filterMs: 60_000,
    key: "1m",
    label: "1 min",
    queryHours: 1,
    sampleCount: 24,
  },
  {
    description: "Last hour",
    filterMs: 60 * 60_000,
    key: "1h",
    label: "1 hour",
    queryHours: 1,
    sampleCount: 60,
  },
  {
    description: "Last 24 hours",
    filterMs: 24 * 60 * 60_000,
    key: "24h",
    label: "24 hours",
    queryHours: 24,
    sampleCount: 96,
  },
  {
    description: "Last 7 days",
    filterMs: 7 * 24 * 60 * 60_000,
    key: "7d",
    label: "7 days",
    queryHours: 24 * 7,
    sampleCount: 140,
  },
];

export const HISTORY_RANGE_BY_KEY: Record<HistoryRangeKey, HistoryRangePreset> =
  HISTORY_RANGE_PRESETS.reduce<Record<HistoryRangeKey, HistoryRangePreset>>(
    (accumulator, preset) => {
      accumulator[preset.key] = preset;
      return accumulator;
    },
    {} as Record<HistoryRangeKey, HistoryRangePreset>,
  );

export function downsampleReadings(
  readings: AirQualityReading[],
  targetPoints = 72,
): AirQualityReading[] {
  if (readings.length <= targetPoints) {
    return readings;
  }

  const step = (readings.length - 1) / (targetPoints - 1);
  const sampled: AirQualityReading[] = [];

  for (let index = 0; index < targetPoints; index += 1) {
    sampled.push(readings[Math.round(index * step)]);
  }

  return sampled;
}

export function filterReadingsToRange(
  readings: AirQualityReading[],
  rangeKey: HistoryRangeKey,
): AirQualityReading[] {
  if (readings.length === 0) {
    return readings;
  }

  const preset = HISTORY_RANGE_BY_KEY[rangeKey];
  const latestTimestamp = new Date(readings[readings.length - 1].timestamp).getTime();
  const cutoff = latestTimestamp - preset.filterMs;

  return readings.filter(
    (reading) => new Date(reading.timestamp).getTime() >= cutoff,
  );
}

export function buildAxisIndexes(length: number, targetCount = 4): number[] {
  if (length <= 1) {
    return [0];
  }

  const indexes = new Set<number>();

  for (let step = 0; step < targetCount; step += 1) {
    indexes.add(Math.round((step / (targetCount - 1)) * (length - 1)));
  }

  return Array.from(indexes).sort((left, right) => left - right);
}
