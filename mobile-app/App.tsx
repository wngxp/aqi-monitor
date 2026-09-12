import {
  startTransition,
  useDeferredValue,
  useEffect,
  useRef,
  useState,
} from "react";
import { StatusBar } from "expo-status-bar";
import { SafeAreaProvider, SafeAreaView } from "react-native-safe-area-context";

import { AppBackground } from "./src/components/AppBackground";
import { TabBar, type AppTab } from "./src/components/TabBar";
import {
  HISTORY_RANGE_BY_KEY,
  type HistoryRangeKey,
} from "./src/lib/chart";
import {
  fetchHistory,
  fetchLatestReading,
  fetchOutdoorSnapshot,
  outdoorApiConfigured,
} from "./src/lib/api";
import { HistoryScreen } from "./src/screens/HistoryScreen";
import { HomeScreen } from "./src/screens/HomeScreen";
import type { AirQualityReading, OutdoorSnapshot } from "./src/types";
import { palette } from "./src/theme";

type HistoryState = {
  cache: Partial<Record<string, AirQualityReading[]>>;
  error: string | null;
  isLoading: boolean;
  isRefreshing: boolean;
  lastUpdatedAt: Date | null;
};

type LatestState = {
  error: string | null;
  isLoading: boolean;
  isRefreshing: boolean;
  lastUpdatedAt: Date | null;
  latest: AirQualityReading | null;
};

type OutdoorState = {
  error: string | null;
  isLoading: boolean;
  isRefreshing: boolean;
  lastUpdatedAt: Date | null;
  outdoor: OutdoorSnapshot | null;
};

const initialHistoryState: HistoryState = {
  cache: {},
  error: null,
  isLoading: true,
  isRefreshing: false,
  lastUpdatedAt: null,
};

const initialLatestState: LatestState = {
  error: null,
  isLoading: true,
  isRefreshing: false,
  lastUpdatedAt: null,
  latest: null,
};

const initialOutdoorState: OutdoorState = {
  error: null,
  isLoading: outdoorApiConfigured,
  isRefreshing: false,
  lastUpdatedAt: null,
  outdoor: null,
};

export default function App() {
  const [activeTab, setActiveTab] = useState<AppTab>("home");
  const [historyRange, setHistoryRange] = useState<HistoryRangeKey>("24h");
  const [historyState, setHistoryState] =
    useState<HistoryState>(initialHistoryState);
  const [latestState, setLatestState] = useState<LatestState>(initialLatestState);
  const [outdoorState, setOutdoorState] =
    useState<OutdoorState>(initialOutdoorState);
  const historyInFlightRef = useRef(false);
  const latestInFlightRef = useRef(false);
  const outdoorInFlightRef = useRef(false);
  const historyCacheKey = String(HISTORY_RANGE_BY_KEY[historyRange].queryHours);

  const deferredHistory = useDeferredValue(historyState.cache[historyCacheKey] ?? []);

  const loadLatest = async (reason: "initial" | "manual" | "poll") => {
    if (latestInFlightRef.current) {
      return;
    }

    latestInFlightRef.current = true;
    setLatestState((current) => ({
      ...current,
      error: reason === "initial" && !current.latest ? null : current.error,
      isLoading: reason === "initial" && !current.latest,
      isRefreshing: reason !== "initial" || Boolean(current.latest),
    }));

    try {
      const latest = await fetchLatestReading();

      startTransition(() => {
        setLatestState({
          error: null,
          isLoading: false,
          isRefreshing: false,
          lastUpdatedAt: new Date(),
          latest,
        });
      });
    } catch (error) {
      setLatestState((current) => ({
        ...current,
        error:
          error instanceof Error
            ? error.message
            : "Something went wrong while loading sensor data.",
        isLoading: false,
        isRefreshing: false,
      }));
    } finally {
      latestInFlightRef.current = false;
    }
  };

  const loadHistory = async (
    rangeKey: HistoryRangeKey,
    reason: "initial" | "manual" | "poll",
  ) => {
    if (historyInFlightRef.current) {
      return;
    }

    const preset = HISTORY_RANGE_BY_KEY[rangeKey];
    const cacheKey = String(preset.queryHours);

    historyInFlightRef.current = true;
    setHistoryState((current) => ({
      ...current,
      error: reason === "initial" && !current.cache[cacheKey] ? null : current.error,
      isLoading: reason === "initial" && !current.cache[cacheKey],
      isRefreshing: reason !== "initial" || Boolean(current.cache[cacheKey]),
    }));

    try {
      const history = await fetchHistory(preset.queryHours);

      startTransition(() => {
        setHistoryState((current) => ({
          ...current,
          cache: {
            ...current.cache,
            [cacheKey]: history,
          },
          error: null,
          isLoading: false,
          isRefreshing: false,
          lastUpdatedAt: new Date(),
        }));
      });
    } catch (error) {
      setHistoryState((current) => ({
        ...current,
        error:
          error instanceof Error
            ? error.message
            : "Something went wrong while loading history data.",
        isLoading: false,
        isRefreshing: false,
      }));
    } finally {
      historyInFlightRef.current = false;
    }
  };

  const loadOutdoor = async (reason: "initial" | "manual" | "poll") => {
    if (!outdoorApiConfigured || outdoorInFlightRef.current) {
      return;
    }

    outdoorInFlightRef.current = true;
    setOutdoorState((current) => ({
      ...current,
      error: reason === "initial" && !current.outdoor ? null : current.error,
      isLoading: reason === "initial" && !current.outdoor,
      isRefreshing: reason !== "initial" || Boolean(current.outdoor),
    }));

    try {
      const outdoor = await fetchOutdoorSnapshot();

      startTransition(() => {
        setOutdoorState({
          error: null,
          isLoading: false,
          isRefreshing: false,
          lastUpdatedAt: new Date(),
          outdoor,
        });
      });
    } catch (error) {
      setOutdoorState((current) => ({
        ...current,
        error:
          error instanceof Error
            ? error.message
            : "Something went wrong while loading outdoor data.",
        isLoading: false,
        isRefreshing: false,
      }));
    } finally {
      outdoorInFlightRef.current = false;
    }
  };

  useEffect(() => {
    void loadLatest("initial");
    void loadHistory(historyRange, "initial");
    void loadOutdoor("initial");
  }, []);

  useEffect(() => {
    if (!historyState.cache[historyCacheKey]) {
      void loadHistory(historyRange, "initial");
    }
  }, [historyCacheKey, historyRange, historyState.cache]);

  useEffect(() => {
    const intervalId = setInterval(() => {
      void loadLatest("poll");

      if (activeTab === "history") {
        void loadHistory(historyRange, "poll");
      }
    }, 30_000);

    return () => {
      clearInterval(intervalId);
    };
  }, [activeTab, historyRange]);

  useEffect(() => {
    if (!outdoorApiConfigured) {
      return;
    }

    const intervalId = setInterval(() => {
      if (activeTab === "home") {
        void loadOutdoor("poll");
      }
    }, 300_000);

    return () => {
      clearInterval(intervalId);
    };
  }, [activeTab]);

  const refreshNow = () => {
    void loadLatest("manual");

    if (activeTab === "home") {
      void loadOutdoor("manual");
    }

    if (activeTab === "history") {
      void loadHistory(historyRange, "manual");
    }
  };

  return (
    <SafeAreaProvider>
      <StatusBar style="dark" />
      <SafeAreaView
        edges={["top", "left", "right"]}
        style={{ backgroundColor: palette.canvas, flex: 1 }}
      >
        <AppBackground />
        {activeTab === "home" ? (
          <HomeScreen
            apiBaseUrl={
              process.env.EXPO_PUBLIC_API_BASE_URL ?? "http://10.24.31.48:8000"
            }
            error={latestState.error}
            isLoading={latestState.isLoading}
            isRefreshing={latestState.isRefreshing}
            lastUpdatedAt={latestState.lastUpdatedAt}
            latest={latestState.latest}
            onRefresh={refreshNow}
            outdoorEnabled={outdoorApiConfigured}
            outdoor={outdoorState.outdoor}
            outdoorError={outdoorState.error}
            outdoorIsLoading={outdoorState.isLoading}
          />
        ) : (
          <HistoryScreen
            error={historyState.error}
            history={deferredHistory}
            historyRange={historyRange}
            isLoading={historyState.isLoading}
            isRefreshing={historyState.isRefreshing}
            lastUpdatedAt={historyState.lastUpdatedAt}
            onHistoryRangeChange={setHistoryRange}
            onRefresh={refreshNow}
          />
        )}
        <TabBar activeTab={activeTab} onTabPress={setActiveTab} />
      </SafeAreaView>
    </SafeAreaProvider>
  );
}
