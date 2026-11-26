import { useMemo } from "react";
import { EDispatchType, ESound } from "@/types/bridge";
import type { TUiSound } from "@/types/bridge";
import { useAppBridge } from "@/bridge/useAppBridge";

export function useUiSound(): TUiSound {
  const bridge = useAppBridge();

  return useMemo(() => {
    const play = (sound: ESound): void => bridge.dispatch({ type: EDispatchType.AudioSound, sound });

    return {
      play,
      hover: () => play(ESound.Hover),
      click: () => play(ESound.Click),
      start: () => play(ESound.Start),
    };
  }, [bridge]);
}
