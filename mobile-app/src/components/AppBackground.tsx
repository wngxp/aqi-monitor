import { StyleSheet, View } from "react-native";

import { palette } from "../theme";

export function AppBackground() {
  return (
    <View pointerEvents="none" style={StyleSheet.absoluteFill}>
      <View style={[styles.orb, styles.orbOne]} />
      <View style={[styles.orb, styles.orbTwo]} />
      <View style={[styles.orb, styles.orbThree]} />
    </View>
  );
}

const styles = StyleSheet.create({
  orb: {
    borderRadius: 999,
    position: "absolute",
  },
  orbOne: {
    backgroundColor: "#DDEFD9",
    height: 260,
    left: -80,
    opacity: 0.95,
    top: -10,
    width: 260,
  },
  orbThree: {
    backgroundColor: "#F2DBC9",
    bottom: 120,
    height: 240,
    opacity: 0.65,
    right: -90,
    width: 240,
  },
  orbTwo: {
    backgroundColor: palette.panel,
    height: 280,
    opacity: 0.55,
    right: -50,
    top: 90,
    width: 280,
  },
});
