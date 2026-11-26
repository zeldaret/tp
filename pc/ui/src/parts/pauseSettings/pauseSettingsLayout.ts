import type { TUiScale } from "@/types/engine";
import type { TSettingsLayout } from "@/types/settings";
import { pageContent, snapBox } from "@/engine/boxes";
import { settingsLayout } from "@/parts/settings/settingsLayout";

const areaShare = 0.56;

export function pauseSettingsLayout(ui: TUiScale): TSettingsLayout {
  const content = pageContent(ui);
  const area = snapBox({ ...content, width: Math.round(content.width * areaShare) });

  return settingsLayout(ui, area, area.width);
}
