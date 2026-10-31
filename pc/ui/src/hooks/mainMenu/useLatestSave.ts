import { useState } from "react";
import { useBridgeEvent, useBridgeQuery } from "creact";
import { EBridgeEvent, EBridgeQuery } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import type { TLatestSave, TSaveFile, TSaveSlot } from "@/types/saves";
import { useAppBridge } from "@/bridge/useAppBridge";

function newestSlot(files: readonly TSaveFile[]): TSaveSlot | null {
  let latest: TSaveSlot | null = null;
  for (const file of files) {
    for (const slot of file.slots) {
      if (slot.empty) continue;

      if (!latest || (slot.lastPlayedISO ?? "") > (latest.lastPlayedISO ?? "")) latest = slot;
    }
  }

  return latest;
}

export function useLatestSave(): TLatestSave {
  const bridge = useAppBridge();
  const query = useBridgeQuery(bridge, EBridgeQuery.SavesList);
  const [pushed, setPushed] = useState<TSaveFile[] | null>(null);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.SavesChanged) setPushed(event.files);
  });

  const files = pushed ?? query.data;
  if (!files) return { loading: true, save: null };

  return { loading: false, save: newestSlot(files) };
}
