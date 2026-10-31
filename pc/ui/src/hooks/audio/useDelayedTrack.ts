import { useEffect, useRef } from "react";
import { EDispatchType } from "@/types/bridge";
import type { ETrack } from "@/types/bridge";
import { useAppBridge } from "@/bridge/useAppBridge";

export function useDelayedTrack(track: ETrack, delayMs: number, playing: boolean, fadeMs?: number): void {
  const bridge = useAppBridge();
  const started = useRef(false);

  useEffect(() => {
    if (!playing) return;

    const timer = setTimeout(() => {
      started.current = true;
      bridge.dispatch({ type: EDispatchType.AudioPlay, track });
    }, delayMs);

    return () => clearTimeout(timer);
  }, [bridge, track, delayMs, playing]);

  useEffect(() => {
    if (playing || !started.current) return;

    started.current = false;
    bridge.dispatch({ type: EDispatchType.AudioStop, track, fadeMs });
  }, [bridge, track, fadeMs, playing]);
}
