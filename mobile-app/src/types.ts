export type AirQualityReading = {
  co2: number;
  humidity_bme: number;
  humidity_dht: number;
  pm1: number;
  pm10: number;
  pm25: number;
  pressure: number;
  temp_bme: number;
  temp_dht: number;
  timestamp: string;
};

export type MetricKey = Exclude<keyof AirQualityReading, "timestamp">;
