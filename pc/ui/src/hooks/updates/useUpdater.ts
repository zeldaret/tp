import { useState } from "react";
import { useBridgeEvent, useBridgeQuery } from "@getcreact/creact";
import { EBridgeEvent, EBridgeQuery, EDispatchType } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import type { TUpdater, TUpdateState } from "@/types/updates";
import { useAppBridge } from "@/bridge/useAppBridge";

export function useUpdater(): TUpdater {
  const bridge = useAppBridge();
  const query = useBridgeQuery(bridge, EBridgeQuery.UpdaterState);
  const [pushed, setPushed] = useState<TUpdateState | null>(null);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.UpdaterChanged) setPushed(event.state);
  });

  return {
    state: pushed ?? query.data ?? null,
    actions: {
      check: () => bridge.dispatch({ type: EDispatchType.UpdaterCheck }),
      install: () => bridge.dispatch({ type: EDispatchType.UpdaterInstall }),
      restart: () => bridge.dispatch({ type: EDispatchType.UpdaterRestart }),
      acknowledge: () => bridge.dispatch({ type: EDispatchType.UpdaterAcknowledge }),
      openPage: (url) => bridge.dispatch({ type: EDispatchType.UpdaterOpen, url }),
    },
  };
}
