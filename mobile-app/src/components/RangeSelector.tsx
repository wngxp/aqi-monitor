import { Pressable, StyleSheet, Text, View } from "react-native";

import {
  HISTORY_RANGE_PRESETS,
  type HistoryRangeKey,
} from "../lib/chart";
import { fonts, palette } from "../theme";

type RangeSelectorProps = {
  activeKey: HistoryRangeKey;
  onChange: (key: HistoryRangeKey) => void;
};

export function RangeSelector({ activeKey, onChange }: RangeSelectorProps) {
  return (
    <View style={styles.wrap}>
      {HISTORY_RANGE_PRESETS.map((preset) => {
        const isActive = preset.key === activeKey;

        return (
          <Pressable
            key={preset.key}
            onPress={() => onChange(preset.key)}
            style={[styles.chip, isActive ? styles.activeChip : null]}
          >
            <Text style={[styles.label, isActive ? styles.activeLabel : null]}>
              {preset.label}
            </Text>
          </Pressable>
        );
      })}
    </View>
  );
}

const styles = StyleSheet.create({
  activeChip: {
    backgroundColor: palette.ink,
    borderColor: palette.ink,
  },
  activeLabel: {
    color: palette.panel,
  },
  chip: {
    alignItems: "center",
    backgroundColor: "#FFF7EFE8",
    borderColor: palette.stroke,
    borderRadius: 999,
    borderWidth: 1,
    minWidth: 72,
    paddingHorizontal: 14,
    paddingVertical: 10,
  },
  label: {
    color: palette.ink,
    fontFamily: fonts.body,
    fontSize: 13,
    fontWeight: "700",
  },
  wrap: {
    flexDirection: "row",
    flexWrap: "wrap",
    gap: 10,
    marginBottom: 18,
  },
});
