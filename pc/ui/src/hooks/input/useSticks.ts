import { useEffect, useState } from "react";
import { useBridgeEvent } from "@getcreact/creact";
import { EBridgeEvent, EDispatchType } from "@/types/bridge";
import type { TEvent, TSticks } from "@/types/bridge";
import { useAppBridge } from "@/bridge/useAppBridge";

const centred: TSticks = { lx: 0, ly: 0, rx: 0, ry: 0 };

export function useSticks(active: boolean): TSticks {
  const bridge = useAppBridge();
  const [sticks, setSticks] = useState(centred);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.InputSticks) setSticks({ lx: event.lx, ly: event.ly, rx: event.rx, ry: event.ry });
  });

  useEffect(() => {
    if (!active) return;

    bridge.dispatch({ type: EDispatchType.InputSticksWatch, active: true });

    return () => bridge.dispatch({ type: EDispatchType.InputSticksWatch, active: false });
  }, [active]);

  return sticks;
}
