import { StyleSheet, Text, View } from "react-native";

import { fonts, palette } from "../theme";

type MetricRow = {
  accent?: string;
  label: string;
  unit: string;
  value: string;
};

type MetricCardProps = {
  subtitle?: string;
  title: string;
  tone: string;
  rows: MetricRow[];
};

export function MetricCard({
  subtitle,
  title,
  tone,
  rows,
}: MetricCardProps) {
  return (
    <View style={[styles.card, { borderColor: `${tone}26` }]}>
      <View style={[styles.ribbon, { backgroundColor: tone }]} />
      <Text style={styles.title}>{title}</Text>
      {subtitle ? <Text style={styles.subtitle}>{subtitle}</Text> : null}
      <View style={styles.rows}>
        {rows.map((row) => (
          <View key={row.label} style={styles.row}>
            <View style={styles.rowLabelWrap}>
              <View
                style={[
                  styles.dot,
                  { backgroundColor: row.accent ?? tone },
                ]}
              />
              <Text style={styles.rowLabel}>{row.label}</Text>
            </View>
            <Text style={styles.value}>
              {row.value}
              <Text style={styles.unit}> {row.unit}</Text>
            </Text>
          </View>
        ))}
      </View>
    </View>
  );
}

const styles = StyleSheet.create({
  card: {
    backgroundColor: "#FFFDF9E8",
    borderRadius: 28,
    borderWidth: 1,
    marginBottom: 16,
    overflow: "hidden",
    padding: 18,
    shadowColor: palette.shadow,
    shadowOffset: { width: 0, height: 18 },
    shadowOpacity: 1,
    shadowRadius: 28,
  },
  dot: {
    borderRadius: 999,
    height: 9,
    marginRight: 8,
    width: 9,
  },
  ribbon: {
    alignSelf: "flex-start",
    borderRadius: 999,
    height: 8,
    marginBottom: 14,
    width: 48,
  },
  row: {
    alignItems: "center",
    flexDirection: "row",
    justifyContent: "space-between",
  },
  rowLabel: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 14,
    fontWeight: "600",
  },
  rowLabelWrap: {
    alignItems: "center",
    flexDirection: "row",
  },
  rows: {
    gap: 14,
  },
  subtitle: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 13,
    marginBottom: 18,
  },
  title: {
    color: palette.ink,
    fontFamily: fonts.display,
    fontSize: 20,
    fontWeight: "700",
    marginBottom: 6,
  },
  unit: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 15,
    fontWeight: "600",
  },
  value: {
    color: palette.ink,
    fontFamily: fonts.display,
    fontSize: 24,
    fontWeight: "700",
    letterSpacing: -0.7,
  },
});
