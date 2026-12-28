import { EPauseZone } from "@/types/pause";
import type { TPauseFocus } from "@/types/pause";
import { ERoute } from "@/types/router";
import { pauseBugReportIndex, pauseModsIndex, pauseMoreIndex, pauseScreenshotsIndex, pauseSettingsIndex } from "@/parts/pause/pauseItems";

const returnFocus: Readonly<Partial<Record<ERoute, TPauseFocus>>> = {
  [ERoute.PauseSettings]: { zone: EPauseZone.Main, index: pauseSettingsIndex },
  [ERoute.Mods]: { zone: EPauseZone.Main, index: pauseModsIndex },
  [ERoute.PauseScreenshots]: { zone: EPauseZone.More, index: pauseScreenshotsIndex },
  [ERoute.BugReport]: { zone: EPauseZone.More, index: pauseBugReportIndex },
  [ERoute.Updates]: { zone: EPauseZone.Main, index: pauseMoreIndex },
};

export function pauseReturnFocus(from: ERoute | null): TPauseFocus {
  return (from && returnFocus[from]) || { zone: EPauseZone.Main, index: 0 };
}
