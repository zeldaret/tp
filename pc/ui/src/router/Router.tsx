import { useEffect, useMemo, useState } from "react";
import { useBridgeEvent, useBridgeQuery } from "@getcreact/creact";
import { useAppBridge } from "@/bridge/useAppBridge";
import { EBridgeEvent, EBridgeQuery } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { EMenuScreen, ERoute } from "@/types/router";
import { useModLinkRoute } from "@/hooks/modBrowser/useModLinkRoute";
import type { TNavigation, TRouterState } from "@/types/router";
import { menuRoute } from "@/utils/router/menuRoute";
import { RouterContext } from "./routerContext";
import { ROUTES } from "./routes";

export function Router() {
  const bridge = useAppBridge();
  const boot = useBridgeQuery(bridge, EBridgeQuery.BootState);
  const [state, setState] = useState<TRouterState>({ route: ERoute.Rainfall, leaving: null, from: null });
  const [menu, setMenu] = useState(EMenuScreen.Main);

  const navigation = useMemo<TNavigation>(
    () => ({
      go: (next) => setState((current) => (current.route === next ? current : { route: next, leaving: current.route, from: current.route })),
      replace: (next) => setState((current) => ({ route: next, leaving: null, from: current.route })),
      settle: () => setState((current) => ({ ...current, leaving: null })),
    }),
    [],
  );

  const crashed = boot.data?.phase === "crash";
  const booting = boot.data === null && boot.error === null;
  const route = crashed ? ERoute.Crash : state.route;

  const bootedIntoGame = boot.data?.phase === "game";
  useEffect(() => {
    if (!bootedIntoGame) return;
    setState((current) => (current.route === ERoute.Rainfall ? { route: ERoute.Game, leaving: null, from: current.route } : current));
  }, [bootedIntoGame]);

  useBridgeEvent<TEvent>((event) => {
    if (crashed) return;

    if (event.type === EBridgeEvent.StartFailed) {
      setState((current) => (current.route === ERoute.Game && current.from ? { route: current.from, leaving: null, from: current.from } : current));
      return;
    }

    const next = menuRoute(event);
    if (next) navigation.replace(next);
    if (event.type === EBridgeEvent.MenuOpen && event.screen === EMenuScreen.Pause) setMenu(EMenuScreen.Pause);
    else if (event.type === EBridgeEvent.MenuOpen && event.screen === EMenuScreen.Main) setMenu(EMenuScreen.Main);
  });

  useModLinkRoute(navigation, route);

  if (booting) return null;

  const shown = ROUTES.filter((entry) => entry.route === route || (!crashed && entry.route === state.leaving));

  return (
    <>
      {shown.map(({ route: shownRoute, screen: Screen }) => (
        <RouterContext.Provider
          key={shownRoute}
          value={{
            ...navigation,
            route: shownRoute,
            from: state.from,
            inGame: menu === EMenuScreen.Pause,
            leaving: shownRoute === state.leaving,
            entering: shownRoute === route && state.leaving !== null,
          }}
        >
          <Screen />
        </RouterContext.Provider>
      ))}
    </>
  );
}
