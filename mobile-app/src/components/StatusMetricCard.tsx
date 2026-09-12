import { Pressable, StyleSheet, Text, View } from "react-native";

import { fonts, palette } from "../theme";

type StatusMetricCardProps = {
  accent: string;
  hint?: string;
  isSelected?: boolean;
  label: string;
  onPress?: () => void;
  status: string;
  title: string;
  unit: string;
  value: string;
};

export function StatusMetricCard({
  accent,
  hint,
  isSelected = false,
  label,
  onPress,
  status,
  title,
  unit,
  value,
}: StatusMetricCardProps) {
  const content = (
    <>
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
      {hint ? <Text style={styles.hint}>{hint}</Text> : null}
    </>
  );

  if (onPress) {
    return (
      <Pressable
        onPress={onPress}
        style={({ pressed }) => [
          styles.card,
          { borderColor: isSelected ? accent : `${accent}35` },
          isSelected ? styles.selectedCard : null,
          pressed ? styles.pressedCard : null,
        ]}
      >
        {content}
      </Pressable>
    );
  }

  return <View style={[styles.card, { borderColor: `${accent}35` }]}>{content}</View>;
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
  hint: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 12,
    marginTop: 8,
  },
  label: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 14,
    marginTop: 10,
  },
  pressedCard: {
    opacity: 0.94,
    transform: [{ scale: 0.995 }],
  },
  selectedCard: {
    borderWidth: 1.5,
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
