import { useEffect } from "react";
import { EDispatchType } from "@/types/bridge";
import type { TCollectModel } from "@/types/saves";
import { useAppBridge } from "@/bridge/useAppBridge";

export function useCollectModel(model: TCollectModel | null): void {
  const bridge = useAppBridge();
  const kind = model?.model;
  const pieces = model?.pieces;

  useEffect(() => {
    if (!kind || pieces === undefined) return;

    bridge.dispatch({ type: EDispatchType.CollectShow, model: kind, pieces });

    return () => bridge.dispatch({ type: EDispatchType.CollectHide });
  }, [bridge, kind, pieces]);
}
