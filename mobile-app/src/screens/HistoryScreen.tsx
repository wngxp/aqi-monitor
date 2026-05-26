import {
  ActivityIndicator,
  RefreshControl,
  ScrollView,
  StyleSheet,
  Text,
} from "react-native";

import { LineChartCard } from "../components/LineChartCard";
import { ScreenHeader } from "../components/ScreenHeader";
import { downsampleReadings } from "../lib/chart";
import { formatChartTime, formatUpdatedAt } from "../lib/format";
import { palette, fonts } from "../theme";
import type { AirQualityReading } from "../types";

type HistoryScreenProps = {
  error: string | null;
  history: AirQualityReading[];
  isLoading: boolean;
  isRefreshing: boolean;
  lastUpdatedAt: Date | null;
  onRefresh: () => void;
};

export function HistoryScreen({
  error,
  history,
  isLoading,
  isRefreshing,
  lastUpdatedAt,
  onRefresh,
}: HistoryScreenProps) {
  const sampledReadings = downsampleReadings(history, 72);
  const firstLabel = sampledReadings[0]
    ? formatChartTime(sampledReadings[0].timestamp)
    : "24h ago";
  const lastLabel = sampledReadings[sampledReadings.length - 1]
    ? formatChartTime(sampledReadings[sampledReadings.length - 1].timestamp)
    : "Now";

  return (
    <ScrollView
      contentContainerStyle={styles.content}
      refreshControl={
        <RefreshControl refreshing={isRefreshing && !isLoading} onRefresh={onRefresh} />
      }
      showsVerticalScrollIndicator={false}
    >
      <ScreenHeader
        badge="24 Hour View"
        meta={`Updated ${formatUpdatedAt(lastUpdatedAt)} | Window ${firstLabel} to ${lastLabel}`}
        subtitle="Each chart auto-refreshes every 30 seconds and follows the same FastAPI history feed."
        title="History lines"
      />

      {error ? <Text style={styles.error}>{error}</Text> : null}

      {isLoading && history.length === 0 ? (
        <>
          <ActivityIndicator color={palette.ink} size="large" />
          <Text style={styles.loadingText}>Loading the first 24-hour slice...</Text>
        </>
      ) : null}

      {sampledReadings.length > 0 ? (
        <>
          <LineChartCard
            caption={`From ${firstLabel} to ${lastLabel}`}
            series={[
              {
                color: palette.teal,
                label: "DHT11",
                unit: "°C",
                values: sampledReadings.map((reading) => reading.temp_dht),
              },
              {
                color: palette.orange,
                label: "BME280",
                unit: "°C",
                values: sampledReadings.map((reading) => reading.temp_bme),
              },
            ]}
            title="Temperature"
          />
          <LineChartCard
            caption={`From ${firstLabel} to ${lastLabel}`}
            series={[
              {
                color: palette.cyan,
                label: "DHT11",
                unit: "%",
                values: sampledReadings.map((reading) => reading.humidity_dht),
              },
              {
                color: palette.blue,
                label: "BME280",
                unit: "%",
                values: sampledReadings.map((reading) => reading.humidity_bme),
              },
            ]}
            title="Humidity"
          />
          <LineChartCard
            caption={`From ${firstLabel} to ${lastLabel}`}
            series={[
              {
                color: palette.blue,
                label: "Pressure",
                unit: "hPa",
                values: sampledReadings.map((reading) => reading.pressure),
              },
            ]}
            title="Pressure"
          />
          <LineChartCard
            caption={`From ${firstLabel} to ${lastLabel}`}
            series={[
              {
                color: palette.gold,
                label: "CO2",
                unit: "ppm",
                values: sampledReadings.map((reading) => reading.co2),
              },
            ]}
            title="CO2"
          />
          <LineChartCard
            caption={`From ${firstLabel} to ${lastLabel}`}
            series={[
              {
                color: palette.green,
                label: "PM1.0",
                unit: "ug/m3",
                values: sampledReadings.map((reading) => reading.pm1),
              },
            ]}
            title="PM1.0"
          />
          <LineChartCard
            caption={`From ${firstLabel} to ${lastLabel}`}
            series={[
              {
                color: palette.orange,
                label: "PM2.5",
                unit: "ug/m3",
                values: sampledReadings.map((reading) => reading.pm25),
              },
            ]}
            title="PM2.5"
          />
          <LineChartCard
            caption={`From ${firstLabel} to ${lastLabel}`}
            series={[
              {
                color: palette.berry,
                label: "PM10",
                unit: "ug/m3",
                values: sampledReadings.map((reading) => reading.pm10),
              },
            ]}
            title="PM10"
          />
        </>
      ) : null}
    </ScrollView>
  );
}

const styles = StyleSheet.create({
  content: {
    paddingBottom: 140,
    paddingHorizontal: 18,
    paddingTop: 18,
  },
  error: {
    backgroundColor: "#FFF1EB",
    borderColor: "#F2B9A2",
    borderRadius: 20,
    borderWidth: 1,
    color: palette.red,
    fontFamily: fonts.body,
    fontSize: 14,
    lineHeight: 20,
    marginBottom: 16,
    padding: 14,
  },
  loadingText: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 15,
    marginBottom: 16,
    marginTop: 12,
    textAlign: "center",
  },
});
