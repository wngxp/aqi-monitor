import { palette } from "../theme";

export function formatNumber(value: number, digits = 1): string {
  return value.toFixed(digits);
}

export function formatUpdatedAt(date: Date | null): string {
  if (!date) {
    return "Waiting for first sync";
  }

  return date.toLocaleTimeString([], {
    hour: "2-digit",
    minute: "2-digit",
    second: "2-digit",
  });
}

export function formatChartTime(timestamp: string): string {
  return new Date(timestamp).toLocaleTimeString([], {
    hour: "2-digit",
    minute: "2-digit",
  });
}

export function pm25Tone(value: number) {
  if (value <= 12) {
    return { color: palette.green, label: "Good" };
  }
  if (value <= 35) {
    return { color: palette.gold, label: "Moderate" };
  }
  if (value <= 55) {
    return { color: palette.orange, label: "Sensitive" };
  }
  return { color: palette.red, label: "Unhealthy" };
}

export function co2Tone(value: number) {
  if (value <= 800) {
    return { color: palette.green, label: "Fresh" };
  }
  if (value <= 1000) {
    return { color: palette.gold, label: "Acceptable" };
  }
  if (value <= 1500) {
    return { color: palette.orange, label: "Stuffy" };
  }
  return { color: palette.red, label: "Ventilate" };
}
