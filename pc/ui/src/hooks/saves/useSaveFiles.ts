import { useState } from "react";
import { useBridgeEvent, useBridgeQuery } from "@getcreact/creact";
import { EBridgeEvent, EBridgeQuery } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import type { TSaveFile } from "@/types/saves";
import { useAppBridge } from "@/bridge/useAppBridge";

export function useSaveFiles(): TSaveFile[] | null {
  const bridge = useAppBridge();
  const query = useBridgeQuery(bridge, EBridgeQuery.SavesList);
  const [pushed, setPushed] = useState<TSaveFile[] | null>(null);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.SavesChanged) setPushed(event.files);
  });

  return pushed ?? query.data;
}
