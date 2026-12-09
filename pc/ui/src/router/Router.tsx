import { useEffect, useMemo, useState } from "react";
import { useBridgeEvent, useBridgeQuery } from "creact";
import { useAppBridge } from "@/bridge/useAppBridge";
import { EBridgeQuery } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { ERoute } from "@/types/router";
import type { TNavigation, TRouterState } from "@/types/router";
import { menuRoute } from "@/utils/router/menuRoute";
import { RouterContext } from "./routerContext";
import { ROUTES } from "./routes";

export function Router() {
  const bridge = useAppBridge();
  const boot = useBridgeQuery(bridge, EBridgeQuery.BootState);
  const [state, setState] = useState<TRouterState>({ route: ERoute.Rainfall, leaving: null, from: null });

  const navigation = useMemo<TNavigation>(
    () => ({
      go: (next) => setState((current) => (current.route === next ? current : { route: next, leaving: current.route, from: current.route })),
      replace: (next) => setState((current) => ({ route: next, leaving: null, from: current.route })),
      settle: () => setState((current) => ({ ...current, leaving: null })),
    }),
    [],
  );

  const bootedIntoGame = boot.data?.phase === "game";
  useEffect(() => {
    if (!bootedIntoGame) return;
    setState((current) => (current.route === ERoute.Rainfall ? { route: ERoute.Game, leaving: null, from: current.route } : current));
  }, [bootedIntoGame]);

  useBridgeEvent<TEvent>((event) => {
    const next = menuRoute(event);
    if (next) navigation.replace(next);
  });

  const shown = ROUTES.filter(({ route }) => route === state.route || route === state.leaving);

  return (
    <>
      {shown.map(({ route, screen: Screen }) => (
        <RouterContext.Provider
          key={route}
          value={{ ...navigation, route, from: state.from, leaving: route === state.leaving, entering: route === state.route && state.leaving !== null }}
        >
          <Screen />
        </RouterContext.Provider>
      ))}
    </>
  );
}
