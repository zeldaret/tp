import { EDispatchType } from "@/types/bridge";
import type { TGameStart } from "@/types/bridge";
import { ERoute } from "@/types/router";
import { useAppBridge } from "@/bridge/useAppBridge";
import { useMusicControl, useUiSound } from "@/hooks";
import { useRouter } from "@/router/routerContext";

const musicFadeMS = 200;

export function useStartGame(): (start: TGameStart) => void {
  const bridge = useAppBridge();
  const router = useRouter();
  const sound = useUiSound();
  const music = useMusicControl();

  return (start) => {
    sound.start();
    music.stopAll(musicFadeMS);
    bridge.dispatch({ type: EDispatchType.GameStart, ...start });
    router.replace(ERoute.Game);
  };
}
