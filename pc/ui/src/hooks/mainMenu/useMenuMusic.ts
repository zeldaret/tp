import { ETrack } from "@/types/bridge";
import { useMusic } from "@/hooks";
import { useMenuPreferences } from "./useMenuPreferences";

const menuDelayMS = 500;
const menuFadeMS = 600;

export function useMenuMusic(leaving: boolean, enabled = true): void {
  const { musicMuted } = useMenuPreferences();

  useMusic(ETrack.Rain, { enabled });
  useMusic(ETrack.Menu, { delayMs: menuDelayMS, fadeMs: menuFadeMS, enabled: enabled && !leaving && !musicMuted });
}
