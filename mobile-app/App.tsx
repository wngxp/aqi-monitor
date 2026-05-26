import {
  startTransition,
  useDeferredValue,
  useEffect,
  useEffectEvent,
  useRef,
  useState,
} from "react";
import { StatusBar } from "expo-status-bar";
import { SafeAreaProvider, SafeAreaView } from "react-native-safe-area-context";

import { AppBackground } from "./src/components/AppBackground";
import { TabBar, type AppTab } from "./src/components/TabBar";
import { fetchHistory, fetchLatestReading } from "./src/lib/api";
import { HistoryScreen } from "./src/screens/HistoryScreen";
import { HomeScreen } from "./src/screens/HomeScreen";
import type { AirQualityReading } from "./src/types";
import { palette } from "./src/theme";

type SnapshotState = {
  error: string | null;
  history: AirQualityReading[];
  isLoading: boolean;
  isRefreshing: boolean;
  lastUpdatedAt: Date | null;
  latest: AirQualityReading | null;
};

const initialState: SnapshotState = {
  error: null,
  history: [],
  isLoading: true,
  isRefreshing: false,
  lastUpdatedAt: null,
  latest: null,
};

export default function App() {
  const [activeTab, setActiveTab] = useState<AppTab>("home");
  const [snapshot, setSnapshot] = useState<SnapshotState>(initialState);
  const inFlightRef = useRef(false);
  const deferredHistory = useDeferredValue(snapshot.history);

  const fetchSnapshot = async (reason: "initial" | "manual" | "poll") => {
    if (inFlightRef.current) {
      return;
    }

    inFlightRef.current = true;
    setSnapshot((current) => ({
      ...current,
      error: reason === "initial" && !current.latest ? null : current.error,
      isLoading: reason === "initial" && !current.latest,
      isRefreshing: reason !== "initial" || Boolean(current.latest),
    }));

    try {
      const [latest, history] = await Promise.all([
        fetchLatestReading(),
        fetchHistory(24),
      ]);

      startTransition(() => {
        setSnapshot({
          error: null,
          history,
          isLoading: false,
          isRefreshing: false,
          lastUpdatedAt: new Date(),
          latest,
        });
      });
    } catch (error) {
      setSnapshot((current) => ({
        ...current,
        error:
          error instanceof Error
            ? error.message
            : "Something went wrong while loading sensor data.",
        isLoading: false,
        isRefreshing: false,
      }));
    } finally {
      inFlightRef.current = false;
    }
  };

  const pollServer = useEffectEvent(() => {
    void fetchSnapshot("poll");
  });

  useEffect(() => {
    void fetchSnapshot("initial");

    const intervalId = setInterval(() => {
      pollServer();
    }, 30_000);

    return () => {
      clearInterval(intervalId);
    };
  }, []);

  const refreshNow = () => {
    void fetchSnapshot("manual");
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
            apiBaseUrl={process.env.EXPO_PUBLIC_API_BASE_URL ?? "http://cortex:8000"}
            error={snapshot.error}
            isLoading={snapshot.isLoading}
            isRefreshing={snapshot.isRefreshing}
            lastUpdatedAt={snapshot.lastUpdatedAt}
            latest={snapshot.latest}
            onRefresh={refreshNow}
          />
        ) : (
          <HistoryScreen
            error={snapshot.error}
            history={deferredHistory}
            isLoading={snapshot.isLoading}
            isRefreshing={snapshot.isRefreshing}
            lastUpdatedAt={snapshot.lastUpdatedAt}
            onRefresh={refreshNow}
          />
        )}
        <TabBar activeTab={activeTab} onTabPress={setActiveTab} />
      </SafeAreaView>
    </SafeAreaProvider>
  );
}
