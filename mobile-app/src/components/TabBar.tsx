import { Pressable, StyleSheet, Text, View } from "react-native";

import { fonts, palette } from "../theme";

export type AppTab = "home" | "history";

type TabBarProps = {
  activeTab: AppTab;
  onTabPress: (tab: AppTab) => void;
};

const tabs: { key: AppTab; label: string }[] = [
  { key: "home", label: "Latest" },
  { key: "history", label: "History" },
];

export function TabBar({ activeTab, onTabPress }: TabBarProps) {
  return (
    <View style={styles.wrap}>
      <View style={styles.bar}>
        {tabs.map((tab) => {
          const isActive = tab.key === activeTab;

          return (
            <Pressable
              key={tab.key}
              onPress={() => onTabPress(tab.key)}
              style={[styles.tab, isActive ? styles.activeTab : null]}
            >
              <Text style={[styles.label, isActive ? styles.activeLabel : null]}>
                {tab.label}
              </Text>
            </Pressable>
          );
        })}
      </View>
    </View>
  );
}

const styles = StyleSheet.create({
  activeLabel: {
    color: palette.panel,
  },
  activeTab: {
    backgroundColor: palette.ink,
  },
  bar: {
    backgroundColor: "#FFF7EFEE",
    borderColor: "#E8DAC8",
    borderRadius: 28,
    borderWidth: 1,
    flexDirection: "row",
    padding: 8,
    shadowColor: palette.shadow,
    shadowOffset: { width: 0, height: 18 },
    shadowOpacity: 1,
    shadowRadius: 28,
  },
  label: {
    color: palette.ink,
    fontFamily: fonts.body,
    fontSize: 14,
    fontWeight: "700",
  },
  tab: {
    alignItems: "center",
    borderRadius: 22,
    flex: 1,
    paddingVertical: 14,
  },
  wrap: {
    bottom: 18,
    left: 18,
    position: "absolute",
    right: 18,
  },
});
