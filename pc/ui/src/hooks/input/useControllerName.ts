import { useState } from "react";
import { useBridgeEvent, useBridgeQuery } from "@getcreact/creact";
import { EBridgeEvent, EBridgeQuery } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { useAppBridge } from "@/bridge/useAppBridge";

export function useControllerName(): string {
  const bridge = useAppBridge();
  const controller = useBridgeQuery(bridge, EBridgeQuery.InputController);
  const [current, setCurrent] = useState<string | null>(null);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.ControllerConnected || event.type === EBridgeEvent.ControllerDisconnected) setCurrent(event.current);
  });

  const none = "No controller connected";
  if (current !== null) return current || none;
  if (!controller.data) return "";

  return controller.data.connected ? controller.data.name : none;
}
