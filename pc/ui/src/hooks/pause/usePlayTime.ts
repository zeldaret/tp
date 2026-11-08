import { useBridgeQuery } from "creact";
import { EBridgeQuery } from "@/types/bridge";
import type { TPlayTime } from "@/types/pause";
import { useAppBridge } from "@/bridge/useAppBridge";

export function usePlayTime(): TPlayTime | null {
  const bridge = useAppBridge();
  const query = useBridgeQuery(bridge, EBridgeQuery.GamePlayTime);

  return query.data as TPlayTime ?? null;
}
