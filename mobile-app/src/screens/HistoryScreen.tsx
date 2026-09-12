import {
  ActivityIndicator,
  RefreshControl,
  ScrollView,
  StyleSheet,
  Text,
  View,
} from "react-native";

import { LineChartCard } from "../components/LineChartCard";
import { RangeSelector } from "../components/RangeSelector";
import { ScreenHeader } from "../components/ScreenHeader";
import {
  downsampleReadings,
  filterReadingsToRange,
  HISTORY_RANGE_BY_KEY,
  type HistoryRangeKey,
} from "../lib/chart";
import { formatHistoryTick, formatUpdatedAt } from "../lib/format";
import { fonts, palette } from "../theme";
import type { AirQualityReading } from "../types";

type HistoryScreenProps = {
  error: string | null;
  history: AirQualityReading[];
  historyRange: HistoryRangeKey;
  isLoading: boolean;
  isRefreshing: boolean;
  lastUpdatedAt: Date | null;
  onHistoryRangeChange: (key: HistoryRangeKey) => void;
  onRefresh: () => void;
};

export function HistoryScreen({
  error,
  history,
  historyRange,
  isLoading,
  isRefreshing,
  lastUpdatedAt,
  onHistoryRangeChange,
  onRefresh,
}: HistoryScreenProps) {
  const rangePreset = HISTORY_RANGE_BY_KEY[historyRange];
  const filteredReadings = filterReadingsToRange(history, historyRange);
  const sampledReadings = downsampleReadings(
    filteredReadings,
    rangePreset.sampleCount,
  );
  const firstLabel = sampledReadings[0]
    ? formatHistoryTick(sampledReadings[0].timestamp, historyRange)
    : rangePreset.label;
  const lastLabel = sampledReadings[sampledReadings.length - 1]
    ? formatHistoryTick(
        sampledReadings[sampledReadings.length - 1].timestamp,
        historyRange,
      )
    : "Now";
  const timestamps = sampledReadings.map((reading) => reading.timestamp);

  return (
    <ScrollView
      contentContainerStyle={styles.content}
      refreshControl={
        <RefreshControl refreshing={isRefreshing && !isLoading} onRefresh={onRefresh} />
      }
      showsVerticalScrollIndicator={false}
    >
      <ScreenHeader
        badge="Interactive History"
        meta={`Updated ${formatUpdatedAt(lastUpdatedAt)} | ${rangePreset.description}`}
        subtitle="Hold on any chart to inspect a point, then drag like a stock chart. Use the range pills to zoom out."
        title="History lines"
      />

      {error ? <Text style={styles.error}>{error}</Text> : null}

      <RangeSelector activeKey={historyRange} onChange={onHistoryRangeChange} />

      <View style={styles.noteCard}>
        <Text style={styles.noteTitle}>How to read this</Text>
        <Text style={styles.noteText}>
          X-axis is time from {firstLabel} to {lastLabel}. Y-axis is the actual
          value for that metric. Press and hold to see the exact timestamp and
          reading.
        </Text>
        {historyRange === "1m" ? (
          <Text style={styles.noteText}>
            The monitor posts about once per minute, so the 1 minute view is
            intentionally sparse.
          </Text>
        ) : null}
      </View>

      {isLoading && history.length === 0 ? (
        <>
          <ActivityIndicator color={palette.ink} size="large" />
          <Text style={styles.loadingText}>Loading the first history slice...</Text>
        </>
      ) : null}

      {sampledReadings.length > 0 ? (
        <>
          <LineChartCard
            caption={`Window ${firstLabel} to ${lastLabel}`}
            rangeKey={historyRange}
            series={[
              {
                color: palette.teal,
                label: "DHT11",
                precision: 1,
                unit: "°C",
                values: sampledReadings.map((reading) => reading.temp_dht),
              },
              {
                color: palette.orange,
                label: "BME280",
                precision: 1,
                unit: "°C",
                values: sampledReadings.map((reading) => reading.temp_bme),
              },
            ]}
            timestamps={timestamps}
            title="Temperature"
            yAxisPrecision={1}
          />
          <LineChartCard
            caption={`Window ${firstLabel} to ${lastLabel}`}
            rangeKey={historyRange}
            series={[
              {
                color: palette.cyan,
                label: "DHT11",
                precision: 1,
                unit: "%",
                values: sampledReadings.map((reading) => reading.humidity_dht),
              },
              {
                color: palette.blue,
                label: "BME280",
                precision: 1,
                unit: "%",
                values: sampledReadings.map((reading) => reading.humidity_bme),
              },
            ]}
            timestamps={timestamps}
            title="Humidity"
            yAxisPrecision={1}
          />
          <LineChartCard
            caption={`Window ${firstLabel} to ${lastLabel}`}
            rangeKey={historyRange}
            series={[
              {
                color: palette.blue,
                label: "Pressure",
                precision: 1,
                unit: "hPa",
                values: sampledReadings.map((reading) => reading.pressure),
              },
            ]}
            timestamps={timestamps}
            title="Pressure"
            yAxisPrecision={1}
          />
          <LineChartCard
            caption={`Window ${firstLabel} to ${lastLabel}`}
            rangeKey={historyRange}
            series={[
              {
                color: palette.gold,
                label: "CO2",
                precision: 0,
                unit: "ppm",
                values: sampledReadings.map((reading) => reading.co2),
              },
            ]}
            timestamps={timestamps}
            title="CO2"
            yAxisPrecision={0}
          />
          <LineChartCard
            caption={`Window ${firstLabel} to ${lastLabel}`}
            rangeKey={historyRange}
            series={[
              {
                color: palette.green,
                label: "PM1.0",
                precision: 0,
                unit: "ug/m3",
                values: sampledReadings.map((reading) => reading.pm1),
              },
            ]}
            timestamps={timestamps}
            title="PM1.0"
            yAxisPrecision={0}
          />
          <LineChartCard
            caption={`Window ${firstLabel} to ${lastLabel}`}
            rangeKey={historyRange}
            series={[
              {
                color: palette.orange,
                label: "PM2.5",
                precision: 0,
                unit: "ug/m3",
                values: sampledReadings.map((reading) => reading.pm25),
              },
            ]}
            timestamps={timestamps}
            title="PM2.5"
            yAxisPrecision={0}
          />
          <LineChartCard
            caption={`Window ${firstLabel} to ${lastLabel}`}
            rangeKey={historyRange}
            series={[
              {
                color: palette.berry,
                label: "PM10",
                precision: 0,
                unit: "ug/m3",
                values: sampledReadings.map((reading) => reading.pm10),
              },
            ]}
            timestamps={timestamps}
            title="PM10"
            yAxisPrecision={0}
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
  noteCard: {
    backgroundColor: "#FFF9F1E8",
    borderColor: palette.stroke,
    borderRadius: 24,
    borderWidth: 1,
    marginBottom: 18,
    padding: 16,
  },
  noteText: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 14,
    lineHeight: 20,
    marginTop: 6,
  },
  noteTitle: {
    color: palette.ink,
    fontFamily: fonts.display,
    fontSize: 17,
    fontWeight: "700",
  },
});
