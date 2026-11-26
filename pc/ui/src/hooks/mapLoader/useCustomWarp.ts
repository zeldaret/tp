import { useState } from "react";
import { useAppBridge } from "@/bridge/useAppBridge";
import { EDispatchType } from "@/types/bridge";
import type { TMapCustomWarp, TMapStage, TMapTarget } from "@/types/mapLoader";

export function useCustomWarp(stage: TMapStage | null): TMapCustomWarp {
  const bridge = useAppBridge();
  const [target, setTarget] = useState<TMapTarget>({ room: 0, spawn: 0, layer: 0 });

  return {
    target,
    step: (field, delta) => setTarget((previous) => ({ ...previous, [field]: Math.max(0, previous[field] + delta) })),
    warp: () => {
      if (stage) bridge.dispatch({ type: EDispatchType.MapWarp, stage: stage.id, ...target });
    },
  };
}
