import { useRef, useState } from "react";
import {
  LayoutChangeEvent,
  PanResponder,
  StyleSheet,
  Text,
  View,
} from "react-native";
import Svg, {
  Circle,
  G,
  Line,
  Polyline,
  Rect,
  Text as SvgText,
} from "react-native-svg";

import { buildAxisIndexes, type HistoryRangeKey } from "../lib/chart";
import {
  formatAxisValue,
  formatHistoryTick,
  formatHistoryTooltip,
} from "../lib/format";
import { fonts, palette } from "../theme";

type ChartSeries = {
  color: string;
  label: string;
  precision?: number;
  unit: string;
  values: number[];
};

type LineChartCardProps = {
  caption: string;
  rangeKey: HistoryRangeKey;
  series: ChartSeries[];
  timestamps: string[];
  title: string;
  yAxisPrecision?: number;
};

const chartHeight = 224;
const leftAxisWidth = 50;
const plotBottom = 36;
const plotRight = 14;
const plotTop = 14;
const tooltipWidth = 170;

export function LineChartCard({
  caption,
  rangeKey,
  series,
  timestamps,
  title,
  yAxisPrecision = 1,
}: LineChartCardProps) {
  const [width, setWidth] = useState(340);
  const [activeIndex, setActiveIndex] = useState<number | null>(null);
  const interactionRef = useRef({
    plotLeft: leftAxisWidth,
    plotWidth: 120,
    pointCount: 0,
  });

  const pointCount = Math.min(
    timestamps.length,
    ...series.map((item) => item.values.length),
  );
  const safeTimestamps = timestamps.slice(0, pointCount);
  const safeSeries = series.map((item) => ({
    ...item,
    values: item.values.slice(0, pointCount),
  }));
  const allValues = safeSeries
    .flatMap((item) => item.values)
    .filter(Number.isFinite);

  if (allValues.length === 0 || pointCount === 0) {
    return (
      <View style={styles.card}>
        <Text style={styles.title}>{title}</Text>
        <Text style={styles.caption}>{caption}</Text>
        <Text style={styles.empty}>No history yet.</Text>
      </View>
    );
  }

  const rawMinValue = Math.min(...allValues);
  const rawMaxValue = Math.max(...allValues);
  const rawRange = rawMaxValue - rawMinValue;
  const domainPadding =
    rawRange === 0 ? Math.max(Math.abs(rawMaxValue) * 0.1, 1) : rawRange * 0.14;
  const minValue = rawMinValue - domainPadding;
  const maxValue = rawMaxValue + domainPadding;
  const paddedRange = maxValue - minValue;
  const plotWidth = Math.max(width - leftAxisWidth - plotRight, 120);
  const plotHeight = chartHeight - plotTop - plotBottom;
  const gridSteps = [0, 0.25, 0.5, 0.75, 1];
  const xAxisIndexes = buildAxisIndexes(pointCount, 4);
  const inspectorIndex = activeIndex ?? pointCount - 1;

  interactionRef.current = {
    plotLeft: leftAxisWidth,
    plotWidth,
    pointCount,
  };

  const onLayout = (event: LayoutChangeEvent) => {
    setWidth(event.nativeEvent.layout.width);
  };

  const updateActiveIndex = (locationX: number) => {
    const {
      plotLeft,
      plotWidth: currentPlotWidth,
      pointCount: currentPointCount,
    } = interactionRef.current;
    const clamped = Math.min(
      Math.max(locationX - plotLeft, 0),
      currentPlotWidth,
    );
    const nextIndex =
      currentPointCount <= 1
        ? 0
        : Math.round((clamped / currentPlotWidth) * (currentPointCount - 1));

    setActiveIndex(nextIndex);
  };

  const panResponder = useRef(
    PanResponder.create({
      onMoveShouldSetPanResponder: () => true,
      onPanResponderGrant: (event) => {
        updateActiveIndex(event.nativeEvent.locationX);
      },
      onPanResponderMove: (event) => {
        updateActiveIndex(event.nativeEvent.locationX);
      },
      onPanResponderRelease: () => {
        setActiveIndex(null);
      },
      onPanResponderTerminate: () => {
        setActiveIndex(null);
      },
      onStartShouldSetPanResponder: () => true,
    }),
  ).current;

  const activeX =
    pointCount <= 1
      ? leftAxisWidth + plotWidth / 2
      : leftAxisWidth + (inspectorIndex / (pointCount - 1)) * plotWidth;
  const tooltipX = Math.min(
    Math.max(activeX - tooltipWidth / 2, leftAxisWidth),
    width - tooltipWidth - plotRight,
  );

  return (
    <View style={styles.card}>
      <Text style={styles.title}>{title}</Text>
      <Text style={styles.caption}>{caption}</Text>
      <View style={styles.inspector}>
        <Text style={styles.inspectorTimestamp}>
          {formatHistoryTooltip(safeTimestamps[inspectorIndex], rangeKey)}
        </Text>
        <View style={styles.legend}>
          {safeSeries.map((item) => (
            <View key={item.label} style={styles.legendChip}>
              <View style={[styles.legendDot, { backgroundColor: item.color }]} />
              <Text style={styles.legendLabel}>
                {item.label}:{" "}
                <Text style={styles.legendValue}>
                  {item.values[inspectorIndex]?.toFixed(
                    item.precision ?? (item.unit === "ppm" ? 0 : 1),
                  )}
                  {item.unit}
                </Text>
              </Text>
            </View>
          ))}
        </View>
      </View>
      <View
        onLayout={onLayout}
        style={styles.chartShell}
        {...panResponder.panHandlers}
      >
        <Svg height={chartHeight} width={width}>
          <Rect
            fill="#FFF9F1"
            height={plotHeight}
            rx={18}
            width={plotWidth}
            x={leftAxisWidth}
            y={plotTop}
          />
          {gridSteps.map((step) => {
            const y = plotTop + plotHeight * step;
            const value = maxValue - paddedRange * step;

            return (
              <G key={step}>
                <Line
                  stroke="#D8CEBF"
                  strokeDasharray="4 7"
                  strokeWidth={1}
                  x1={leftAxisWidth}
                  x2={leftAxisWidth + plotWidth}
                  y1={y}
                  y2={y}
                />
                <SvgText
                  fill={palette.muted}
                  fontFamily={fonts.body}
                  fontSize="11"
                  textAnchor="end"
                  x={leftAxisWidth - 8}
                  y={y + 4}
                >
                  {formatAxisValue(value, yAxisPrecision)}
                </SvgText>
              </G>
            );
          })}
          {xAxisIndexes.map((index) => {
            const x =
              pointCount <= 1
                ? leftAxisWidth + plotWidth / 2
                : leftAxisWidth + (index / (pointCount - 1)) * plotWidth;

            return (
              <G key={`${index}-${safeTimestamps[index]}`}>
                <Line
                  stroke="#E6DACB"
                  strokeWidth={1}
                  x1={x}
                  x2={x}
                  y1={plotTop}
                  y2={plotTop + plotHeight}
                />
                <SvgText
                  fill={palette.muted}
                  fontFamily={fonts.body}
                  fontSize="11"
                  textAnchor="middle"
                  x={x}
                  y={chartHeight - 10}
                >
                  {formatHistoryTick(safeTimestamps[index], rangeKey)}
                </SvgText>
              </G>
            );
          })}
          {safeSeries.map((item) => {
            const points = item.values
              .map((value, index) => {
                const x =
                  pointCount <= 1
                    ? leftAxisWidth + plotWidth / 2
                    : leftAxisWidth + (index / (pointCount - 1)) * plotWidth;
                const normalized = (value - minValue) / paddedRange;
                const y = plotTop + plotHeight - normalized * plotHeight;

                return `${x},${y}`;
              })
              .join(" ");

            const activeValue = item.values[inspectorIndex];
            const activeNormalized = (activeValue - minValue) / paddedRange;
            const activeY = plotTop + plotHeight - activeNormalized * plotHeight;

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
                  cx={activeX}
                  cy={activeY}
                  fill={palette.panel}
                  r={5}
                  stroke={item.color}
                  strokeWidth={3}
                />
              </G>
            );
          })}
          <Line
            stroke="#0F1A2052"
            strokeWidth={1.5}
            x1={activeX}
            x2={activeX}
            y1={plotTop}
            y2={plotTop + plotHeight}
          />
          <Rect
            fill="#10212BE8"
            height={26}
            rx={13}
            width={tooltipWidth}
            x={tooltipX}
            y={6}
          />
          <SvgText
            fill={palette.panel}
            fontFamily={fonts.body}
            fontSize="11"
            textAnchor="middle"
            x={tooltipX + tooltipWidth / 2}
            y={23}
          >
            Hold and drag to inspect
          </SvgText>
        </Svg>
      </View>
      <View style={styles.axisLabels}>
        <Text style={styles.axisText}>Y-axis = metric value</Text>
        <Text style={styles.axisText}>X-axis = time</Text>
      </View>
    </View>
  );
}

const styles = StyleSheet.create({
  axisLabels: {
    flexDirection: "row",
    justifyContent: "space-between",
    marginTop: 6,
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
  inspector: {
    marginBottom: 12,
  },
  inspectorTimestamp: {
    color: palette.ink,
    fontFamily: fonts.display,
    fontSize: 15,
    fontWeight: "700",
    marginBottom: 10,
  },
  legend: {
    flexDirection: "row",
    flexWrap: "wrap",
    gap: 10,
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
    marginBottom: 6,
  },
});
