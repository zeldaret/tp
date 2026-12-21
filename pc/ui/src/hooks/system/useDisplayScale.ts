import { useBridgeQuery } from "@getcreact/creact";
import { EBridgeQuery } from "@/types/bridge";
import { useAppBridge } from "@/bridge/useAppBridge";

const defaultScale = 1;

export function useDisplayScale(): number {
  const bridge = useAppBridge();
  const display = useBridgeQuery(bridge, EBridgeQuery.DisplayMetrics);
  const scale = display.data?.contentScale;

  return typeof scale === "number" && scale > 0 ? scale : defaultScale;
}
