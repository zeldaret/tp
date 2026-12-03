import { useRef } from "react";
import { ETrack } from "@/types/bridge";
import { useMusic } from "@/hooks";
import { useMenuPreferences } from "./useMenuPreferences";

const menuDelayMS = 5000;
const menuFadeMS = 600;

export function useMenuMusic(leaving: boolean, enabled = true): void {
  const { musicMuted } = useMenuPreferences();
  const mutedBefore = useRef(false);
  if (musicMuted) mutedBefore.current = true;

  useMusic(ETrack.Rain, { enabled });
  useMusic(ETrack.Menu, {
    delayMs: mutedBefore.current ? 0 : menuDelayMS,
    fadeMs: menuFadeMS,
    enabled: enabled && !leaving && !musicMuted,
  });
}
