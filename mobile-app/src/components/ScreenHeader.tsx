import { StyleSheet, Text, View } from "react-native";

import { fonts, palette } from "../theme";

type ScreenHeaderProps = {
  badge: string;
  meta: string;
  subtitle: string;
  title: string;
};

export function ScreenHeader({
  badge,
  meta,
  subtitle,
  title,
}: ScreenHeaderProps) {
  return (
    <View style={styles.container}>
      <View style={styles.badge}>
        <Text style={styles.badgeText}>{badge}</Text>
      </View>
      <Text style={styles.title}>{title}</Text>
      <Text style={styles.subtitle}>{subtitle}</Text>
      <Text style={styles.meta}>{meta}</Text>
    </View>
  );
}

const styles = StyleSheet.create({
  badge: {
    alignSelf: "flex-start",
    backgroundColor: "#10212BE6",
    borderRadius: 999,
    marginBottom: 12,
    paddingHorizontal: 12,
    paddingVertical: 8,
  },
  badgeText: {
    color: palette.panel,
    fontFamily: fonts.mono,
    fontSize: 11,
    letterSpacing: 1.1,
    textTransform: "uppercase",
  },
  container: {
    marginBottom: 24,
  },
  meta: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 13,
    marginTop: 12,
  },
  subtitle: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 16,
    lineHeight: 23,
    marginTop: 8,
  },
  title: {
    color: palette.ink,
    fontFamily: fonts.display,
    fontSize: 36,
    fontWeight: "700",
    lineHeight: 40,
    letterSpacing: -1.2,
  },
});
