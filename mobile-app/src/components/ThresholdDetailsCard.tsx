import { StyleSheet, Text, View } from "react-native";

import type { ThresholdBand } from "../lib/format";
import { fonts, palette } from "../theme";

type ThresholdDetailsCardProps = {
  activeLabel: string;
  currentValue: string;
  intro: string;
  title: string;
  unit: string;
  bands: ThresholdBand[];
};

export function ThresholdDetailsCard({
  activeLabel,
  currentValue,
  intro,
  title,
  unit,
  bands,
}: ThresholdDetailsCardProps) {
  return (
    <View style={styles.card}>
      <Text style={styles.title}>{title}</Text>
      <Text style={styles.subtitle}>{intro}</Text>
      <Text style={styles.currentValue}>
        Current reading: {currentValue} {unit} in the {activeLabel} band
      </Text>
      <View style={styles.bandList}>
        {bands.map((band) => {
          const isActive = band.label === activeLabel;

          return (
            <View
              key={band.label}
              style={[styles.bandRow, isActive ? styles.activeBandRow : null]}
            >
              <View style={[styles.bandSwatch, { backgroundColor: band.color }]} />
              <View style={styles.bandCopy}>
                <Text style={styles.bandHeading}>
                  {band.label} <Text style={styles.bandRange}>{band.range}</Text>
                </Text>
                <Text style={styles.bandNote}>{band.note}</Text>
              </View>
            </View>
          );
        })}
      </View>
    </View>
  );
}

const styles = StyleSheet.create({
  activeBandRow: {
    backgroundColor: "#FFF6EC",
    borderColor: palette.stroke,
  },
  bandCopy: {
    flex: 1,
  },
  bandHeading: {
    color: palette.ink,
    fontFamily: fonts.display,
    fontSize: 15,
    fontWeight: "700",
  },
  bandList: {
    gap: 10,
  },
  bandNote: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 13,
    lineHeight: 18,
    marginTop: 4,
  },
  bandRange: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 13,
    fontWeight: "600",
  },
  bandRow: {
    alignItems: "flex-start",
    backgroundColor: "#FFFCF8",
    borderRadius: 20,
    borderWidth: 1,
    flexDirection: "row",
    gap: 12,
    padding: 14,
  },
  bandSwatch: {
    borderRadius: 999,
    height: 12,
    marginTop: 2,
    width: 12,
  },
  card: {
    backgroundColor: "#FFFDF9E8",
    borderColor: palette.stroke,
    borderRadius: 28,
    borderWidth: 1,
    marginBottom: 16,
    padding: 18,
    shadowColor: palette.shadow,
    shadowOffset: { width: 0, height: 18 },
    shadowOpacity: 1,
    shadowRadius: 28,
  },
  currentValue: {
    color: palette.ink,
    fontFamily: fonts.body,
    fontSize: 14,
    fontWeight: "600",
    marginBottom: 14,
  },
  subtitle: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 14,
    lineHeight: 20,
    marginBottom: 10,
    marginTop: 8,
  },
  title: {
    color: palette.ink,
    fontFamily: fonts.display,
    fontSize: 21,
    fontWeight: "700",
    letterSpacing: -0.8,
  },
});
