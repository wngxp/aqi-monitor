import { useState } from "react";
import { LayoutChangeEvent, StyleSheet, Text, View } from "react-native";
import Svg, { Circle, G, Line, Polyline } from "react-native-svg";

import { fonts, palette } from "../theme";

type ChartSeries = {
  color: string;
  label: string;
  unit: string;
  values: number[];
};

type LineChartCardProps = {
  caption: string;
  series: ChartSeries[];
  title: string;
};

const chartHeight = 170;
const horizontalPadding = 16;
const verticalPadding = 18;

export function LineChartCard({
  caption,
  series,
  title,
}: LineChartCardProps) {
  const [width, setWidth] = useState(320);

  const allValues = series.flatMap((item) => item.values).filter(Number.isFinite);

  if (allValues.length === 0) {
    return (
      <View style={styles.card}>
        <Text style={styles.title}>{title}</Text>
        <Text style={styles.caption}>{caption}</Text>
        <Text style={styles.empty}>No history yet.</Text>
      </View>
    );
  }

  const minValue = Math.min(...allValues);
  const maxValue = Math.max(...allValues);
  const paddedRange = maxValue === minValue ? 1 : maxValue - minValue;
  const usableWidth = Math.max(width - horizontalPadding * 2, 120);
  const usableHeight = chartHeight - verticalPadding * 2;
  const gridLines = [0, 0.25, 0.5, 0.75, 1];

  const onLayout = (event: LayoutChangeEvent) => {
    setWidth(event.nativeEvent.layout.width);
  };

  return (
    <View style={styles.card}>
      <Text style={styles.title}>{title}</Text>
      <Text style={styles.caption}>{caption}</Text>
      <View style={styles.legend}>
        {series.map((item) => (
          <View key={item.label} style={styles.legendChip}>
            <View style={[styles.legendDot, { backgroundColor: item.color }]} />
            <Text style={styles.legendLabel}>
              {item.label}:{" "}
              <Text style={styles.legendValue}>
                {item.values[item.values.length - 1]?.toFixed(item.unit === "ppm" ? 0 : 1)}
                {item.unit}
              </Text>
            </Text>
          </View>
        ))}
      </View>
      <View onLayout={onLayout} style={styles.chartShell}>
        <Svg height={chartHeight} width={usableWidth}>
          {gridLines.map((step) => {
            const y = verticalPadding + usableHeight * step;

            return (
              <Line
                key={step}
                stroke="#D8CEBF"
                strokeDasharray="4 7"
                strokeWidth={1}
                x1={0}
                x2={usableWidth}
                y1={y}
                y2={y}
              />
            );
          })}
          {series.map((item) => {
            const points = item.values
              .map((value, index) => {
                const x =
                  item.values.length === 1
                    ? usableWidth / 2
                    : (index / (item.values.length - 1)) * usableWidth;
                const normalized = (value - minValue) / paddedRange;
                const y =
                  chartHeight -
                  verticalPadding -
                  normalized * usableHeight;

                return `${x},${y}`;
              })
              .join(" ");

            const lastValue = item.values[item.values.length - 1];
            const lastX =
              item.values.length === 1
                ? usableWidth / 2
                : usableWidth;
            const lastY =
              chartHeight -
              verticalPadding -
              ((lastValue - minValue) / paddedRange) * usableHeight;

            return (
              <G key={item.label}>
                <Polyline
                  fill="none"
                  points={points}
                  stroke={item.color}
                  strokeLinecap="round"
                  strokeLinejoin="round"
                  strokeWidth={3}
                />
                <Circle
                  cx={lastX}
                  cy={lastY}
                  fill={palette.panel}
                  r={4.5}
                  stroke={item.color}
                  strokeWidth={3}
                />
              </G>
            );
          })}
        </Svg>
      </View>
      <View style={styles.axisLabels}>
        <Text style={styles.axisText}>24h ago</Text>
        <Text style={styles.axisText}>
          Min {minValue.toFixed(minValue > 100 ? 0 : 1)}
        </Text>
        <Text style={styles.axisText}>
          Max {maxValue.toFixed(maxValue > 100 ? 0 : 1)}
        </Text>
        <Text style={styles.axisText}>Now</Text>
      </View>
    </View>
  );
}

const styles = StyleSheet.create({
  axisLabels: {
    flexDirection: "row",
    justifyContent: "space-between",
    marginTop: 14,
  },
  axisText: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 12,
  },
  caption: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 13,
    marginBottom: 16,
    marginTop: 6,
  },
  card: {
    backgroundColor: "#FFFDF9E8",
    borderColor: palette.stroke,
    borderRadius: 30,
    borderWidth: 1,
    marginBottom: 18,
    padding: 18,
    shadowColor: palette.shadow,
    shadowOffset: { width: 0, height: 18 },
    shadowOpacity: 1,
    shadowRadius: 28,
  },
  chartShell: {
    overflow: "hidden",
  },
  empty: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 15,
  },
  legend: {
    flexDirection: "row",
    flexWrap: "wrap",
    gap: 10,
    marginBottom: 14,
  },
  legendChip: {
    alignItems: "center",
    flexDirection: "row",
  },
  legendDot: {
    borderRadius: 999,
    height: 10,
    marginRight: 8,
    width: 10,
  },
  legendLabel: {
    color: palette.muted,
    fontFamily: fonts.body,
    fontSize: 13,
  },
  legendValue: {
    color: palette.ink,
    fontFamily: fonts.display,
    fontWeight: "700",
  },
  title: {
    color: palette.ink,
    fontFamily: fonts.display,
    fontSize: 22,
    fontWeight: "700",
    letterSpacing: -0.8,
  },
});
