import { useEffect, useState } from "react";
import { useBridgeEvent } from "@getcreact/creact";
import { EBridgeEvent, EDispatchType } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import type { TRebind, TRebindItem } from "@/types/settings";
import { useAppBridge } from "@/bridge/useAppBridge";

export function useRebind(): TRebind {
  const bridge = useAppBridge();
  const [waitingId, setWaitingId] = useState<string | null>(null);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.SettingRebindResult) setWaitingId(null);
  });

  const start = (item: TRebindItem): void => {
    bridge.dispatch({ type: EDispatchType.SettingRebind, action: item.action, slot: item.slot, source: item.source });
    setWaitingId(item.id);
  };

  useEffect(() => () => bridge.dispatch({ type: EDispatchType.SettingRebindCancel }), []);

  return { waitingId, start };
}
