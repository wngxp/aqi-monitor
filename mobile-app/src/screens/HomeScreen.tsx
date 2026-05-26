import {
  ActivityIndicator,
  RefreshControl,
  ScrollView,
  StyleSheet,
  Text,
  View,
} from "react-native";

import { MetricCard } from "../components/MetricCard";
import { ScreenHeader } from "../components/ScreenHeader";
import { StatusMetricCard } from "../components/StatusMetricCard";
import { co2Tone, formatNumber, formatUpdatedAt, pm25Tone } from "../lib/format";
import { fonts, palette } from "../theme";
import type { AirQualityReading } from "../types";

type HomeScreenProps = {
  apiBaseUrl: string;
  error: string | null;
  isLoading: boolean;
  isRefreshing: boolean;
  lastUpdatedAt: Date | null;
  latest: AirQualityReading | null;
  onRefresh: () => void;
};

export function HomeScreen({
  apiBaseUrl,
  error,
  isLoading,
  isRefreshing,
  lastUpdatedAt,
  latest,
  onRefresh,
}: HomeScreenProps) {
  const pmStatus = pm25Tone(latest?.pm25 ?? 0);
  const co2Status = co2Tone(latest?.co2 ?? 0);

  return (
    <ScrollView
      contentContainerStyle={styles.content}
      refreshControl={
        <RefreshControl refreshing={isRefreshing && !isLoading} onRefresh={onRefresh} />
      }
      showsVerticalScrollIndicator={false}
    >
      <ScreenHeader
        badge="AQI Monitor"
        meta={`Backend: ${apiBaseUrl} | Updated ${formatUpdatedAt(lastUpdatedAt)}`}
        subtitle="A bright dashboard for the latest room conditions from your FastAPI stream."
        title="Live air desk"
      />

      {error ? <Text style={styles.error}>{error}</Text> : null}

      {isLoading && !latest ? (
        <View style={styles.loadingState}>
          <ActivityIndicator color={palette.ink} size="large" />
          <Text style={styles.loadingText}>Pulling the first sensor snapshot...</Text>
        </View>
      ) : null}

      {latest ? (
        <>
          <View style={styles.heroRow}>
            <StatusMetricCard
              accent={pmStatus.color}
              label="PM2.5 follows your sensor thresholds"
              status={pmStatus.label}
              title="PM2.5"
              unit="ug/m3"
              value={latest.pm25.toFixed(0)}
            />
            <StatusMetricCard
              accent={co2Status.color}
              label="CO2 comfort band"
              status={co2Status.label}
              title="CO2"
              unit="ppm"
              value={latest.co2.toFixed(0)}
            />
          </View>

          <MetricCard
            rows={[
              { label: "DHT11", unit: "°C", value: formatNumber(latest.temp_dht) },
              { label: "BME280", unit: "°C", value: formatNumber(latest.temp_bme) },
            ]}
            subtitle="Two independent temperature sensors on the same feed."
            title="Temperature"
            tone={palette.teal}
          />
          <MetricCard
            rows={[
              {
                label: "DHT11",
                unit: "%",
                value: formatNumber(latest.humidity_dht),
              },
              {
                label: "BME280",
                unit: "%",
                value: formatNumber(latest.humidity_bme),
              },
            ]}
            subtitle="Humidity tracks from both sensor packages."
            title="Humidity"
            tone={palette.cyan}
          />

          <View style={styles.metricGrid}>
            <View style={styles.metricCell}>
              <MetricCard
                rows={[
                  {
                    label: "Barometric",
                    unit: "hPa",
                    value: formatNumber(latest.pressure),
                  },
                ]}
                title="Pressure"
                tone={palette.blue}
              />
            </View>
            <View style={styles.metricCell}>
              <MetricCard
                rows={[
                  {
                    accent: palette.green,
                    label: "Fine dust",
                    unit: "ug/m3",
                    value: latest.pm1.toFixed(0),
                  },
                ]}
                title="PM1.0"
                tone={palette.green}
              />
            </View>
            <View style={styles.metricCell}>
              <MetricCard
                rows={[
                  {
                    accent: pmStatus.color,
                    label: "Threshold coded",
                    unit: "ug/m3",
                    value: latest.pm25.toFixed(0),
                  },
                ]}
                title="PM2.5"
                tone={pmStatus.color}
              />
            </View>
            <View style={styles.metricCell}>
              <MetricCard
                rows={[
                  {
                    accent: palette.berry,
                    label: "Coarse dust",
                    unit: "ug/m3",
                    value: latest.pm10.toFixed(0),
                  },
                ]}
                title="PM10"
                tone={palette.berry}
              />
            </View>
          </View>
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
  heroRow: {
    flexDirection: "row",
    gap: 12,
    marginBottom: 16,
  },
  loadingState: {
    alignItems: "center",
    backgroundColor: "#FFFDF9C8",
    borderColor: palette.stroke,
    borderRadius: 28,
    borderWidth: 1,
    marginBottom: 16,
    padding: 28,
  },
  loadingText: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 15,
    marginTop: 12,
  },
  metricCell: {
    flexBasis: "47.5%",
    flexGrow: 1,
  },
  metricGrid: {
    flexDirection: "row",
    flexWrap: "wrap",
    gap: 14,
    justifyContent: "space-between",
  },
});
