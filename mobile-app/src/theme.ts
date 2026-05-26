import { Platform } from "react-native";

export const palette = {
  canvas: "#F4EFE7",
  panel: "#FFFCF8",
  panelMuted: "#F0E6D8",
  ink: "#10212B",
  muted: "#57646E",
  stroke: "#D7CBBB",
  teal: "#1B8C87",
  cyan: "#5AA9D6",
  blue: "#3567A4",
  gold: "#D8A432",
  orange: "#E27B40",
  red: "#D44D35",
  green: "#2E9A66",
  berry: "#A74C79",
  shadow: "#3D24141A",
};

export const fonts = {
  body: Platform.select({ ios: "Avenir Next", default: undefined }),
  display: Platform.select({ ios: "Avenir Next", default: undefined }),
  mono: Platform.select({ ios: "Menlo", default: undefined }),
};
