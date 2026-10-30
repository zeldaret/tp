import { useMemo, useState } from "react";
import { ERoute } from "@/types/router";
import type { TNavigation, TRouterState } from "@/types/router";
import { RouterContext } from "./routerContext";
import { ROUTES } from "./routes";

export function Router() {
  const [state, setState] = useState<TRouterState>({ route: ERoute.Rainfall, leaving: null });

  const navigation = useMemo<TNavigation>(
    () => ({
      go: (next) => setState((current) => (current.route === next ? current : { route: next, leaving: current.route })),
      replace: (next) => setState({ route: next, leaving: null }),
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
          value={{ ...navigation, leaving: route === state.leaving, entering: route === state.route && state.leaving !== null }}
        >
          <Screen />
        </RouterContext.Provider>
      ))}
    </>
  );
}
