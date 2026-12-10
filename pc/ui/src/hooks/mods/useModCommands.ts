import { EDispatchType, ESystemTarget } from "@/types/bridge";
import { ERoute } from "@/types/router";
import type { TMod, TModCommands } from "@/types/mods";
import type { TShowToast } from "@/types/toast";
import { EToastTone } from "@/types/toast";
import { useAppBridge } from "@/bridge/useAppBridge";
import { useUiSound } from "@/hooks";
import { useRouter } from "@/router/routerContext";

export function useModCommands(showToast: TShowToast): TModCommands {
  const bridge = useAppBridge();
  const sound = useUiSound();
  const router = useRouter();

  const browse = (): void => {
    sound.click();
    router.replace(ERoute.ModBrowser);
  };

  const openFolder = (): void => {
    sound.click();
    bridge.dispatch({ type: EDispatchType.SystemOpen, target: ESystemTarget.Mods });
    showToast("Opened the mods folder");
  };

  const reload = (): void => {
    sound.click();
    bridge.dispatch({ type: EDispatchType.ModsRescan });
    showToast("Mods reloaded", EToastTone.Success);
  };

  const toggle = (mod: TMod): void => {
    sound.click();
    bridge.dispatch({ type: EDispatchType.ModEnable, id: mod.id, enabled: !mod.enabled });
  };

  const move = (mod: TMod, index: number): void => {
    bridge.dispatch({ type: EDispatchType.ModMove, id: mod.id, index });
  };

  const placed = (mod: TMod, index: number): void => {
    sound.click();
    showToast(`${mod.name} moved to position ${index + 1}`, EToastTone.Success);
  };

  const openMenu = (mod: TMod): void => {
    sound.click();
    bridge.dispatch({ type: EDispatchType.ModUiShow, modId: mod.id });
  };

  return { browse, openFolder, reload, toggle, move, placed, openMenu };
}
