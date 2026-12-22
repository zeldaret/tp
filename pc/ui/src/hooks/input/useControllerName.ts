import { useState } from "react";
import { useBridgeEvent, useBridgeQuery } from "creact";
import { EBridgeEvent, EBridgeQuery } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { useAppBridge } from "@/bridge/useAppBridge";

export function useControllerName(): string {
  const bridge = useAppBridge();
  const controller = useBridgeQuery(bridge, EBridgeQuery.InputController);
  const [connected, setConnected] = useState<string | null>(null);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.ControllerConnected) setConnected(event.name);
  });

  if (connected !== null) return connected;
  if (!controller.data) return "";

  return controller.data.connected ? controller.data.name : "No controller connected";
}
