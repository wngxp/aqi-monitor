import type { HistoryRangeKey } from "./chart";
import { palette } from "../theme";

export type ThresholdBand = {
  color: string;
  label: string;
  note: string;
  range: string;
};

export const PM25_BANDS: ThresholdBand[] = [
  {
    color: palette.green,
    label: "Good",
    note: "Very low fine-particle load indoors.",
    range: "0-12 ug/m3",
  },
  {
    color: palette.gold,
    label: "Moderate",
    note: "Still okay, but particles are building up.",
    range: "13-35 ug/m3",
  },
  {
    color: palette.orange,
    label: "Sensitive",
    note: "More noticeable for sensitive lungs.",
    range: "36-55 ug/m3",
  },
  {
    color: palette.red,
    label: "Unhealthy",
    note: "Ventilation or filtration is a good idea here.",
    range: "56+ ug/m3",
  },
];

export const CO2_BANDS: ThresholdBand[] = [
  {
    color: palette.green,
    label: "Fresh",
    note: "Air should feel well ventilated.",
    range: "0-800 ppm",
  },
  {
    color: palette.gold,
    label: "Acceptable",
    note: "Still comfortable, but no longer especially fresh.",
    range: "801-1000 ppm",
  },
  {
    color: palette.orange,
    label: "Stuffy",
    note: "A cracked window or ventilation boost would help.",
    range: "1001-1500 ppm",
  },
  {
    color: palette.red,
    label: "Ventilate",
    note: "Air exchange is worth doing soon.",
    range: "1501+ ppm",
  },
];

export function formatNumber(value: number, digits = 1): string {
  return value.toFixed(digits);
}

export function formatNullableNumber(
  value: number | null,
  digits = 1,
): string {
  if (value === null) {
    return "—";
  }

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

export function formatHistoryTick(
  timestamp: string,
  rangeKey: HistoryRangeKey,
): string {
  if (rangeKey === "7d") {
    return new Date(timestamp).toLocaleDateString([], {
      day: "numeric",
      month: "short",
    });
  }

  if (rangeKey === "1m") {
    return new Date(timestamp).toLocaleTimeString([], {
      minute: "2-digit",
      second: "2-digit",
    });
  }

  return new Date(timestamp).toLocaleTimeString([], {
    hour: "2-digit",
    minute: "2-digit",
  });
}

export function formatHistoryTooltip(
  timestamp: string,
  rangeKey: HistoryRangeKey,
): string {
  return new Date(timestamp).toLocaleString([], {
    day: "numeric",
    hour: "2-digit",
    minute: "2-digit",
    month: "short",
    second: rangeKey === "1m" || rangeKey === "1h" ? "2-digit" : undefined,
  });
}

export function formatAxisValue(value: number, digits = 1): string {
  return value.toFixed(digits);
}

export function formatOutdoorTimestamp(timestamp: string | null): string {
  if (!timestamp) {
    return "Waiting for AQICN feed";
  }

  return new Date(timestamp).toLocaleString([], {
    day: "numeric",
    hour: "2-digit",
    minute: "2-digit",
    month: "short",
  });
}

export function pollutantLabel(code: string | null): string {
  if (!code) {
    return "Unknown";
  }

  return code.toUpperCase();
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

export function outdoorAqiTone(value: number) {
  if (value <= 50) {
    return { color: palette.green, label: "Good" };
  }
  if (value <= 100) {
    return { color: palette.gold, label: "Moderate" };
  }
  if (value <= 150) {
    return { color: palette.orange, label: "Sensitive" };
  }
  if (value <= 200) {
    return { color: palette.red, label: "Unhealthy" };
  }
  return { color: palette.berry, label: "Very Unhealthy" };
}
