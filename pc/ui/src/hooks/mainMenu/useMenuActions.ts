import { useEffect, useState } from "react";
import { EDispatchType, EStartMode, ESystemTarget } from "@/types/bridge";
import { EMenuItem } from "@/types/mainMenu";
import { ERoute } from "@/types/router";
import type { TMenuActions, TMenuEntry } from "@/types/mainMenu";
import { useAppBridge } from "@/bridge/useAppBridge";
import { useMusicControl, useUiSound } from "@/hooks";
import { useRouter } from "@/router/routerContext";

const pressMS = 300;
const musicFadeMS = 200;

//TODO could be better

export function useMenuActions(openMore: () => void): TMenuActions {
  const bridge = useAppBridge();
  const router = useRouter();
  const sound = useUiSound();
  const music = useMusicControl();
  const [pressed, setPressed] = useState<EMenuItem | null>(null);

  useEffect(() => {
    if (!pressed) return;

    const release = setTimeout(() => setPressed(null), pressMS);

    return () => clearTimeout(release);
  }, [pressed]);

  const startGame = (mode: EStartMode): void => {
    sound.start();
    music.stopAll(musicFadeMS);
    bridge.dispatch({ type: EDispatchType.GameStart, mode });
    router.replace(ERoute.Game);
  };

  const openSystem = (target: ESystemTarget): void => {
    sound.click();
    bridge.dispatch({ type: EDispatchType.SystemOpen, target });
  };

  const activate = (entry: TMenuEntry): void => {
    setPressed(entry.key);

    switch (entry.key) {
      case EMenuItem.Continue:
        startGame(EStartMode.Continue);
        return;
      case EMenuItem.New:
      case EMenuItem.Classic:
        startGame(EStartMode.New);
        return;
      case EMenuItem.Mods:
        openSystem(ESystemTarget.Mods);
        return;
      case EMenuItem.TexturePacks:
        openSystem(ESystemTarget.TexturePacks);
        return;
      case EMenuItem.More:
        sound.click();
        openMore();
        return;
      case EMenuItem.Quit:
        sound.click();
        bridge.dispatch({ type: EDispatchType.GameExit });
        return;
      case EMenuItem.Load:
      case EMenuItem.Settings:
      case EMenuItem.Screenshots:
      case EMenuItem.Updates:
        sound.click();
        return;
    }
  };

  const back = (): void => {
    sound.click();
    router.go(ERoute.Title);
  };

  return { pressed, activate, back };
}
