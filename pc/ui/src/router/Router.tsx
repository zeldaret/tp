import { useMemo, useState } from "react";
import { ERoute } from "@/types/router";
import type { TNavigation, TRouterState } from "@/types/router";
import { RouterContext } from "./routerContext";
import { ROUTES } from "./routes";

export function Router() {
  const [state, setState] = useState<TRouterState>({ route: ERoute.Rainfall, leaving: null, from: null });

  const navigation = useMemo<TNavigation>(
    () => ({
      go: (next) => setState((current) => (current.route === next ? current : { route: next, leaving: current.route, from: current.route })),
      replace: (next) => setState((current) => ({ route: next, leaving: null, from: current.route })),
      settle: () => setState((current) => ({ ...current, leaving: null })),
    }),
    [],
  );

  const shown = ROUTES.filter(({ route }) => route === state.route || route === state.leaving);

  return (
    <>
      {shown.map(({ route, screen: Screen }) => (
        <RouterContext.Provider
          key={route}
          value={{ ...navigation, from: state.from, leaving: route === state.leaving, entering: route === state.route && state.leaving !== null }}
        >
          <Screen />
        </RouterContext.Provider>
      ))}
    </>
  );
}
