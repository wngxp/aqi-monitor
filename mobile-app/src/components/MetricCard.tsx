import { StyleSheet, Text, View } from "react-native";

import { fonts, palette } from "../theme";

type MetricRow = {
  accent?: string;
  label: string;
  unit: string;
  value: string;
};

type MetricCardProps = {
  compact?: boolean;
  subtitle?: string;
  title: string;
  tone: string;
  rows: MetricRow[];
};

export function MetricCard({
  compact = false,
  subtitle,
  title,
  tone,
  rows,
}: MetricCardProps) {
  return (
    <View
      style={[
        styles.card,
        compact ? styles.compactCard : null,
        { borderColor: `${tone}26` },
      ]}
    >
      <View style={[styles.ribbon, { backgroundColor: tone }]} />
      <Text style={[styles.title, compact ? styles.compactTitle : null]}>
        {title}
      </Text>
      {subtitle ? (
        <Text style={[styles.subtitle, compact ? styles.compactSubtitle : null]}>
          {subtitle}
        </Text>
      ) : null}
      <View style={styles.rows}>
        {rows.map((row) => (
          <View
            key={row.label}
            style={[styles.row, compact ? styles.compactRow : null]}
          >
            <View style={styles.rowLabelWrap}>
              <View
                style={[
                  styles.dot,
                  { backgroundColor: row.accent ?? tone },
                ]}
              />
              <Text style={styles.rowLabel}>{row.label}</Text>
            </View>
            <Text style={[styles.value, compact ? styles.compactValue : null]}>
              {row.value}
              <Text style={[styles.unit, compact ? styles.compactUnit : null]}>
                {" "}
                {row.unit}
              </Text>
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
  compactCard: {
    marginBottom: 0,
    minHeight: 152,
    padding: 16,
  },
  compactRow: {
    alignItems: "flex-start",
    flexDirection: "column",
    gap: 10,
    justifyContent: "flex-start",
  },
  compactSubtitle: {
    marginBottom: 14,
  },
  compactTitle: {
    fontSize: 18,
  },
  compactUnit: {
    fontSize: 13,
  },
  compactValue: {
    fontSize: 22,
    textAlign: "left",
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
    flexShrink: 1,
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
    flexShrink: 1,
    fontFamily: fonts.display,
    fontSize: 24,
    fontWeight: "700",
    letterSpacing: -0.7,
    textAlign: "right",
  },
});
