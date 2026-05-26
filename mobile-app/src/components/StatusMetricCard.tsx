import { StyleSheet, Text, View } from "react-native";

import { fonts, palette } from "../theme";

type StatusMetricCardProps = {
  accent: string;
  label: string;
  status: string;
  title: string;
  unit: string;
  value: string;
};

export function StatusMetricCard({
  accent,
  label,
  status,
  title,
  unit,
  value,
}: StatusMetricCardProps) {
  return (
    <View style={[styles.card, { borderColor: `${accent}35` }]}>
      <View style={styles.topRow}>
        <Text style={styles.title}>{title}</Text>
        <View style={[styles.statusPill, { backgroundColor: `${accent}1A` }]}>
          <Text style={[styles.statusText, { color: accent }]}>{status}</Text>
        </View>
      </View>
      <Text style={[styles.value, { color: accent }]}>
        {value}
        <Text style={styles.unit}> {unit}</Text>
      </Text>
      <Text style={styles.label}>{label}</Text>
    </View>
  );
}

const styles = StyleSheet.create({
  card: {
    backgroundColor: "#FFFDF9F0",
    borderRadius: 30,
    borderWidth: 1,
    flex: 1,
    minHeight: 152,
    padding: 18,
    shadowColor: palette.shadow,
    shadowOffset: { width: 0, height: 18 },
    shadowOpacity: 1,
    shadowRadius: 28,
  },
  label: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 14,
    marginTop: 10,
  },
  statusPill: {
    borderRadius: 999,
    paddingHorizontal: 10,
    paddingVertical: 6,
  },
  statusText: {
    fontFamily: fonts.mono,
    fontSize: 11,
    letterSpacing: 0.9,
    textTransform: "uppercase",
  },
  title: {
    color: palette.ink,
    fontFamily: fonts.display,
    fontSize: 18,
    fontWeight: "700",
  },
  topRow: {
    alignItems: "center",
    flexDirection: "row",
    justifyContent: "space-between",
  },
  unit: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 16,
    fontWeight: "600",
  },
  value: {
    fontFamily: fonts.display,
    fontSize: 36,
    fontWeight: "700",
    letterSpacing: -1.4,
    marginTop: 20,
  },
});
