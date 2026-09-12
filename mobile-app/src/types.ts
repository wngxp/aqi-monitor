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

export type OutdoorSnapshot = {
  aqi: number | null;
  city: string;
  dominantPollutant: string | null;
  humidity: number | null;
  pm10: number | null;
  pm25: number | null;
  pressure: number | null;
  temperature: number | null;
  timestamp: string | null;
  url: string | null;
  wind: number | null;
};
