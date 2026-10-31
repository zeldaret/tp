import { useBridgeQuery } from "creact";
import { EBridgeQuery } from "@/types/bridge";
import type { TSaveSlot } from "@/types/saves";
import { useAppBridge } from "@/bridge/useAppBridge";

export function useLatestSave(): TSaveSlot | null {
  const bridge = useAppBridge();
  const saves = useBridgeQuery(bridge, EBridgeQuery.SavesList);

  let latest: TSaveSlot | null = null;
  for (const file of saves.data ?? []) {
    for (const slot of file.slots) {
      if (slot.empty) continue;

      if (!latest || (slot.lastPlayedISO ?? "") > (latest.lastPlayedISO ?? "")) latest = slot;
    }
  }

  return latest;
}
