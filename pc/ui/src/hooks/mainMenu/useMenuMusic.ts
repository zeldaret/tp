import { ETrack } from "@/types/bridge";
import { useMusic } from "@/hooks";

const menuDelayMS = 5000;
const menuFadeMS = 600;

export function useMenuMusic(leaving: boolean): void {
  useMusic(ETrack.Rain);
  useMusic(ETrack.Menu, { delayMs: menuDelayMS, fadeMs: menuFadeMS, enabled: !leaving });
}
