import { useEffect, useState } from "react";
import { useBridgeEvent } from "@getcreact/creact";
import { EBridgeEvent, EBridgeQuery, EDispatchType } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { EModUiKind } from "@/types/modUi";
import type { TModEmit, TModPanel, TModPanelState, TModState } from "@/types/modUi";
import { useAppBridge } from "@/bridge/useAppBridge";
import { useUiSound } from "@/hooks/audio/useUiSound";
import { loadModUi } from "@/utils/modUi/loadModUi";
import { parseModState } from "@/utils/modUi/parseModState";
import { Log } from "@/utils/log";

export function useModPanel(): TModPanelState {
  const bridge = useAppBridge();
  const sound = useUiSound();
  const [panel, setPanel] = useState<TModPanel | null>(null);
  const [state, setState] = useState<TModState>({});

  const clear = (): void => {
    setPanel(null);
    setState({});
  };

  const open = (modId: string): void => {
    loadModUi(bridge, modId, EModUiKind.Panel)
      .then((loaded) => {
        if (!loaded) return;

        setPanel({ modId, title: loaded.entry.title ?? modId, Panel: loaded.entry.Panel });
        setState(loaded.state);
      })
      .catch((error) => {
        Log.error(`mod panel ${modId} failed to load`, String(error));
        clear();
      });
  };

  const close = (): void => {
    sound.click();
    clear();
    bridge.dispatch({ type: EDispatchType.ModUiHide });
  };

  const emit: TModEmit = (action, data) => {
    if (panel) bridge.dispatch({ type: EDispatchType.ModUiEmit, modId: panel.modId, action, data });
  };

  useEffect(() => {
    bridge
      .query(EBridgeQuery.ModUiPanelActive, undefined)
      .then((active) => {
        if (active.modId) open(active.modId);
      })
      .catch(() => undefined);
  }, [bridge]);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.ModUiPanelShow) open(event.modId);
    else if (event.type === EBridgeEvent.ModUiPanelHide) clear();
    else if (event.type === EBridgeEvent.ModUiState && event.modId === panel?.modId) setState(parseModState(event.state));
  });

  return { panel, state, emit, close };
}
