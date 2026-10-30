import { useBridge } from "creact";
import type { IBridgeQueries, TBridge, TCommand, TEvent } from "@/types/bridge";

export function useAppBridge(): TBridge {
  return useBridge<TCommand, TEvent, IBridgeQueries>();
}
