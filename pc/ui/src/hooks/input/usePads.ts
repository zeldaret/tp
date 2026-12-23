import { useState } from "react";
import { useBridgeEvent, useBridgeQuery } from "@getcreact/creact";
import { EBridgeEvent, EBridgeQuery, EDispatchType } from "@/types/bridge";
import type { TEvent, TPads } from "@/types/bridge";
import { useAppBridge } from "@/bridge/useAppBridge";

export type TPadStore = {
  pads: TPads | undefined;
  assign: (slot: number, id: number) => void;
};

export function usePads(): TPadStore {
  const bridge = useAppBridge();
  const stored = useBridgeQuery(bridge, EBridgeQuery.InputPads);
  const [changed, setChanged] = useState<TPads | null>(null);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.InputPadsChanged) setChanged({ devices: event.devices, slots: event.slots });
  });

  const assign = (slot: number, id: number): void => bridge.dispatch({ type: EDispatchType.InputAssignPad, slot, id });

  return { pads: changed ?? stored.data ?? undefined, assign };
}
