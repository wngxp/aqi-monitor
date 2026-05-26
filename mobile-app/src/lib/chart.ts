import type { AirQualityReading } from "../types";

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
