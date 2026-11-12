import { EDispatchType, ESystemTarget } from "@/types/bridge";
import type { TTexturePack, TTexturePackCommands } from "@/types/texturePacks";
import type { TShowToast } from "@/types/toast";
import { EToastTone } from "@/types/toast";
import { useAppBridge } from "@/bridge/useAppBridge";
import { useUiSound } from "@/hooks";

export function useTexturePackCommands(enabled: boolean, showToast: TShowToast): TTexturePackCommands {
  const bridge = useAppBridge();
  const sound = useUiSound();

  const openFolder = (): void => {
    sound.click();
    bridge.dispatch({ type: EDispatchType.SystemOpen, target: ESystemTarget.TexturePacks });
    showToast("Opened the texture packs folder");
  };

  const reload = (): void => {
    sound.click();
    bridge.dispatch({ type: EDispatchType.TexturePacksRescan });
    showToast("Texture packs reloaded", EToastTone.Success);
  };

  const togglePower = (): void => {
    sound.click();
    bridge.dispatch({ type: EDispatchType.TexturePacksEnable, enabled: !enabled });
    showToast(enabled ? "All texture packs turned off" : "Texture packs turned back on", enabled ? EToastTone.Info : EToastTone.Success);
  };

  const togglePack = (pack: TTexturePack): void => {
    sound.click();
    bridge.dispatch({ type: EDispatchType.TexturePackEnable, id: pack.id, enabled: !pack.enabled });
    showToast(`${pack.name} ${pack.enabled ? "turned off" : "turned on"}`, pack.enabled ? EToastTone.Info : EToastTone.Success);
  };

  const movePack = (pack: TTexturePack, index: number): void => {
    bridge.dispatch({ type: EDispatchType.TexturePackMove, id: pack.id, index });
  };

  const placed = (pack: TTexturePack, index: number): void => {
    sound.click();
    showToast(`${pack.name} moved to position ${index + 1}`, EToastTone.Success);
  };

  return { openFolder, reload, togglePower, togglePack, movePack, placed };
}
