import { useBridgeQuery } from "creact";
import { EBridgeQuery } from "@/types/bridge";
import { useAppBridge } from "@/bridge/useAppBridge";

export function useGameVersion(): string {
  const bridge = useAppBridge();
  const boot = useBridgeQuery(bridge, EBridgeQuery.BootState, undefined);

  return boot.data?.version ?? "";
}
