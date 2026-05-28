import { Linking, Pressable, StyleSheet, Text, View } from "react-native";

import {
  formatNullableNumber,
  formatOutdoorTimestamp,
  outdoorAqiTone,
  pollutantLabel,
} from "../lib/format";
import { fonts, palette } from "../theme";
import type { OutdoorSnapshot } from "../types";

type OutdoorSnapshotCardProps = {
  error: string | null;
  isLoading: boolean;
  outdoor: OutdoorSnapshot | null;
};

type StatProps = {
  digits?: number;
  label: string;
  unit: string;
  value: number | null;
};

function OutdoorStat({ digits = 1, label, unit, value }: StatProps) {
  return (
    <View style={styles.stat}>
      <Text style={styles.statLabel}>{label}</Text>
      <Text style={styles.statValue}>
        {formatNullableNumber(value, digits)}
        <Text style={styles.statUnit}> {unit}</Text>
      </Text>
    </View>
  );
}

export function OutdoorSnapshotCard({
  error,
  isLoading,
  outdoor,
}: OutdoorSnapshotCardProps) {
  const tone = outdoor?.aqi !== null && outdoor?.aqi !== undefined
    ? outdoorAqiTone(outdoor.aqi)
    : null;

  const content = (
    <>
      <View style={styles.header}>
        <View>
          <Text style={styles.kicker}>AQICN outdoor feed</Text>
          <Text style={styles.title}>{outdoor?.city ?? "Shanghai outdoors"}</Text>
        </View>
        {tone ? (
          <View style={[styles.pill, { backgroundColor: `${tone.color}1A` }]}>
            <Text style={[styles.pillText, { color: tone.color }]}>
              {tone.label}
            </Text>
          </View>
        ) : null}
      </View>

      {error ? <Text style={styles.error}>{error}</Text> : null}

      {isLoading && !outdoor ? (
        <Text style={styles.loading}>Loading outdoor weather and AQI...</Text>
      ) : null}

      {outdoor ? (
        <>
          <Text style={styles.meta}>
            Updated {formatOutdoorTimestamp(outdoor.timestamp)} | Dominant pollutant{" "}
            {pollutantLabel(outdoor.dominantPollutant)}
          </Text>
          <Text style={[styles.headlineValue, tone ? { color: tone.color } : null]}>
            {formatNullableNumber(outdoor.aqi, 0)}
            <Text style={styles.headlineUnit}> AQI</Text>
          </Text>
          <View style={styles.statGrid}>
            <OutdoorStat label="PM2.5" unit="ug/m3" value={outdoor.pm25} digits={0} />
            <OutdoorStat label="PM10" unit="ug/m3" value={outdoor.pm10} digits={0} />
            <OutdoorStat label="Temp" unit="°C" value={outdoor.temperature} />
            <OutdoorStat label="Humidity" unit="%" value={outdoor.humidity} />
            <OutdoorStat label="Pressure" unit="hPa" value={outdoor.pressure} />
            <OutdoorStat label="Wind" unit="m/s" value={outdoor.wind} />
          </View>
          <Text style={styles.footer}>
            Tap this panel to open the full AQICN city page.
          </Text>
        </>
      ) : null}
    </>
  );

  if (outdoor?.url) {
    return (
      <Pressable
        onPress={() => {
          void Linking.openURL(outdoor.url!);
        }}
        style={({ pressed }) => [
          styles.card,
          pressed ? styles.cardPressed : null,
        ]}
      >
        {content}
      </Pressable>
    );
  }

  return <View style={styles.card}>{content}</View>;
}

const styles = StyleSheet.create({
  card: {
    backgroundColor: "#FFF9F1E8",
    borderColor: palette.stroke,
    borderRadius: 30,
    borderWidth: 1,
    marginBottom: 16,
    padding: 18,
    shadowColor: palette.shadow,
    shadowOffset: { width: 0, height: 18 },
    shadowOpacity: 1,
    shadowRadius: 28,
  },
  cardPressed: {
    opacity: 0.94,
    transform: [{ scale: 0.995 }],
  },
  error: {
    color: palette.red,
    fontFamily: fonts.body,
    fontSize: 14,
    lineHeight: 20,
    marginTop: 12,
  },
  footer: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 12,
    marginTop: 12,
  },
  headlineUnit: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 17,
    fontWeight: "600",
  },
  headlineValue: {
    color: palette.ink,
    fontFamily: fonts.display,
    fontSize: 38,
    fontWeight: "700",
    letterSpacing: -1.4,
    marginTop: 18,
  },
  header: {
    alignItems: "center",
    flexDirection: "row",
    justifyContent: "space-between",
  },
  kicker: {
    color: palette.muted,
    fontFamily: fonts.mono,
    fontSize: 11,
    letterSpacing: 1,
    textTransform: "uppercase",
  },
  loading: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 14,
    marginTop: 14,
  },
  meta: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 13,
    lineHeight: 19,
    marginTop: 10,
  },
  pill: {
    borderRadius: 999,
    paddingHorizontal: 10,
    paddingVertical: 6,
  },
  pillText: {
    fontFamily: fonts.mono,
    fontSize: 11,
    letterSpacing: 1,
    textTransform: "uppercase",
  },
  stat: {
    backgroundColor: "#FFFCF8",
    borderRadius: 20,
    flexBasis: "47.5%",
    padding: 14,
  },
  statGrid: {
    flexDirection: "row",
    flexWrap: "wrap",
    gap: 10,
    marginTop: 16,
  },
  statLabel: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 13,
    fontWeight: "600",
  },
  statUnit: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 13,
    fontWeight: "600",
  },
  statValue: {
    color: palette.ink,
    fontFamily: fonts.display,
    fontSize: 22,
    fontWeight: "700",
    letterSpacing: -0.8,
    marginTop: 8,
  },
  title: {
    color: palette.ink,
    fontFamily: fonts.display,
    fontSize: 24,
    fontWeight: "700",
    letterSpacing: -0.9,
    marginTop: 4,
  },
});
