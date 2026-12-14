import { useEffect, useState } from "react";
import { EDispatchType, EStartMode } from "@/types/bridge";
import type { TGameStart } from "@/types/bridge";
import { EMenuItem } from "@/types/mainMenu";
import { ERoute } from "@/types/router";
import type { TMenuActions, TMenuEntry, TMenuPreferences } from "@/types/mainMenu";
import { useAppBridge } from "@/bridge/useAppBridge";
import { useUiSound } from "@/hooks";
import { useRouter } from "@/router/routerContext";
import { useStartGame } from "./useStartGame";

const pressMS = 300;

//TODO could be better

export function useMenuActions(openMore: () => void, preferences: TMenuPreferences, beginNewGame: (start: TGameStart) => void): TMenuActions {
  const bridge = useAppBridge();
  const router = useRouter();
  const sound = useUiSound();
  const startGame = useStartGame();
  const [pressed, setPressed] = useState<EMenuItem | null>(null);

  useEffect(() => {
    if (!pressed) return;

    const release = setTimeout(() => setPressed(null), pressMS);

    return () => clearTimeout(release);
  }, [pressed]);

  const activate = (entry: TMenuEntry): void => {
    setPressed(entry.key);

    switch (entry.key) {
      case EMenuItem.Continue:
        startGame({ mode: EStartMode.Continue });
        return;
      case EMenuItem.New:
        beginNewGame({ mode: EStartMode.Fresh });
        return;
      case EMenuItem.Classic:
        startGame({ mode: EStartMode.New });
        return;
      case EMenuItem.Mods:
        sound.click();
        router.replace(ERoute.Mods);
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
        sound.click();
        router.replace(ERoute.Saves);
        return;
      case EMenuItem.Settings:
        sound.click();
        router.replace(ERoute.Settings);
        return;
      case EMenuItem.Screenshots:
        sound.click();
        router.replace(ERoute.Screenshots);
        return;
      case EMenuItem.Updates:
        sound.click();
        router.replace(ERoute.Updates);
        return;
      case EMenuItem.Music:
        sound.click();
        preferences.toggleMusic();
        return;
      case EMenuItem.Backdrop:
        sound.click();
        preferences.toggleScreenshots();
        return;
    }
  };

  const back = (): void => {
    sound.click();
    router.go(ERoute.Title);
  };

  return { pressed, activate, back };
}
