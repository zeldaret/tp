import { EDispatchType, ESystemTarget } from "@/types/bridge";
import type { TMod, TModCommands } from "@/types/mods";
import type { TShowToast } from "@/types/toast";
import { EToastTone } from "@/types/toast";
import { useAppBridge } from "@/bridge/useAppBridge";
import { useUiSound } from "@/hooks";

export function useModCommands(showToast: TShowToast): TModCommands {
  const bridge = useAppBridge();
  const sound = useUiSound();

  const openFolder = (): void => {
    sound.click();
    bridge.dispatch({ type: EDispatchType.SystemOpen, target: ESystemTarget.Mods });
    showToast("Opened the mods folder");
  };

  const toggle = (mod: TMod): void => {
    sound.click();
    bridge.dispatch({ type: EDispatchType.ModEnable, id: mod.id, enabled: !mod.enabled });
    showToast(`${mod.name} ${mod.enabled ? "disabled" : "enabled"}`, mod.enabled ? EToastTone.Info : EToastTone.Success);
  };

  const move = (mod: TMod, index: number): void => {
    bridge.dispatch({ type: EDispatchType.ModMove, id: mod.id, index });
  };

  const placed = (mod: TMod, index: number): void => {
    sound.click();
    showToast(`${mod.name} moved to position ${index + 1}`, EToastTone.Success);
  };

  return { openFolder, toggle, move, placed };
}
