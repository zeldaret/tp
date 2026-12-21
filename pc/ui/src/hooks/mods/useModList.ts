import { useState } from "react";
import { useBridgeEvent, useBridgeQuery } from "@getcreact/creact";
import { EBridgeEvent, EBridgeQuery } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import type { TMod } from "@/types/mods";
import { useAppBridge } from "@/bridge/useAppBridge";

const noMods: TMod[] = [];

export function useModList(): TMod[] | null {
  const bridge = useAppBridge();
  const query = useBridgeQuery(bridge, EBridgeQuery.ModsList);
  const [pushed, setPushed] = useState<TMod[] | null>(null);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.ModsChanged) setPushed(event.mods);
  });

  if (pushed) return pushed;
  if (query.status === "error") return noMods;

  return query.data;
}
