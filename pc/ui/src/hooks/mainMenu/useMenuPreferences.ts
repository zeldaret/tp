import type { TMenuPreferences } from "@/types/mainMenu";
import { useSettingValues } from "@/hooks/settings/useSettingValues";

const musicMutedId = "game.menu_music_muted";
const screenshotsShownId = "game.menu_screenshots";

export function useMenuPreferences(): TMenuPreferences {
  const { values, set } = useSettingValues();
  const musicMuted = values[musicMutedId] === true;
  const screenshotsShown = values[screenshotsShownId] === true;

  return {
    musicMuted,
    screenshotsShown,
    toggleMusic: () => set(musicMutedId, !musicMuted),
    toggleScreenshots: () => set(screenshotsShownId, !screenshotsShown),
  };
}
