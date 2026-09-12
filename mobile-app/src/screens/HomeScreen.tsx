import { useState } from "react";
import {
  ActivityIndicator,
  RefreshControl,
  ScrollView,
  StyleSheet,
  Text,
  View,
} from "react-native";

import { MetricCard } from "../components/MetricCard";
import { OutdoorSnapshotCard } from "../components/OutdoorSnapshotCard";
import { ScreenHeader } from "../components/ScreenHeader";
import { StatusMetricCard } from "../components/StatusMetricCard";
import { ThresholdDetailsCard } from "../components/ThresholdDetailsCard";
import {
  CO2_BANDS,
  PM25_BANDS,
  co2Tone,
  formatNumber,
  formatUpdatedAt,
  pm25Tone,
} from "../lib/format";
import { fonts, palette } from "../theme";
import type { AirQualityReading, OutdoorSnapshot } from "../types";

type ThresholdKey = "co2" | "pm25" | null;

type HomeScreenProps = {
  apiBaseUrl: string;
  error: string | null;
  isLoading: boolean;
  isRefreshing: boolean;
  lastUpdatedAt: Date | null;
  latest: AirQualityReading | null;
  onRefresh: () => void;
  outdoorEnabled: boolean;
  outdoor: OutdoorSnapshot | null;
  outdoorError: string | null;
  outdoorIsLoading: boolean;
};

export function HomeScreen({
  apiBaseUrl,
  error,
  isLoading,
  isRefreshing,
  lastUpdatedAt,
  latest,
  onRefresh,
  outdoorEnabled,
  outdoor,
  outdoorError,
  outdoorIsLoading,
}: HomeScreenProps) {
  const [expandedThreshold, setExpandedThreshold] = useState<ThresholdKey>(null);
  const pmStatus = pm25Tone(latest?.pm25 ?? 0);
  const co2Status = co2Tone(latest?.co2 ?? 0);

  const toggleThreshold = (key: Exclude<ThresholdKey, null>) => {
    setExpandedThreshold((current) => (current === key ? null : key));
  };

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
        subtitle="Live indoor readings with tap-for-context threshold bands, plus a Shanghai outdoor snapshot for comparison."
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
              hint={
                expandedThreshold === "pm25"
                  ? "Tap again to hide PM2.5 thresholds"
                  : "Tap to explain PM2.5 thresholds"
              }
              isSelected={expandedThreshold === "pm25"}
              label="PM2.5 follows your sensor thresholds"
              onPress={() => toggleThreshold("pm25")}
              status={pmStatus.label}
              title="PM2.5"
              unit="ug/m3"
              value={latest.pm25.toFixed(0)}
            />
            <StatusMetricCard
              accent={co2Status.color}
              hint={
                expandedThreshold === "co2"
                  ? "Tap again to hide CO2 thresholds"
                  : "Tap to explain CO2 thresholds"
              }
              isSelected={expandedThreshold === "co2"}
              label="CO2 comfort band"
              onPress={() => toggleThreshold("co2")}
              status={co2Status.label}
              title="CO2"
              unit="ppm"
              value={latest.co2.toFixed(0)}
            />
          </View>

          {expandedThreshold === "pm25" ? (
            <ThresholdDetailsCard
              activeLabel={pmStatus.label}
              bands={PM25_BANDS}
              currentValue={latest.pm25.toFixed(0)}
              intro="These are the exact indoor PM2.5 bands your dashboard colors are using."
              title="PM2.5 thresholds"
              unit="ug/m3"
            />
          ) : null}

          {expandedThreshold === "co2" ? (
            <ThresholdDetailsCard
              activeLabel={co2Status.label}
              bands={CO2_BANDS}
              currentValue={latest.co2.toFixed(0)}
              intro="These CO2 comfort bands help explain when the room starts to feel less fresh."
              title="CO2 thresholds"
              unit="ppm"
            />
          ) : null}

          {outdoorEnabled ? (
            <OutdoorSnapshotCard
              error={outdoorError}
              isLoading={outdoorIsLoading}
              outdoor={outdoor}
            />
          ) : (
            <View style={styles.setupCard}>
              <Text style={styles.setupTitle}>Outdoor comparison</Text>
              <Text style={styles.setupText}>
                Add `EXPO_PUBLIC_AQICN_TOKEN` to `.env` if you want Shanghai
                outdoor AQI, PM2.5, temperature, humidity, pressure, and wind
                on this screen too.
              </Text>
            </View>
          )}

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
                compact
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
                compact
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
                compact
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
                compact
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
  setupCard: {
    backgroundColor: "#FFF9F1E8",
    borderColor: palette.stroke,
    borderRadius: 28,
    borderWidth: 1,
    marginBottom: 16,
    padding: 18,
  },
  setupText: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 14,
    lineHeight: 20,
    marginTop: 8,
  },
  setupTitle: {
    color: palette.ink,
    fontFamily: fonts.display,
    fontSize: 21,
    fontWeight: "700",
  },
});
