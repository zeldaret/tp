import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TSettingsLayout } from "@/types/settings";
import { pageContent } from "@/engine/boxes";
import { phoneSettingsLayout } from "@/parts/settings/phoneSettingsLayout";
import { settingsLayout } from "@/parts/settings/settingsLayout";

function desktopPauseSettings(ui: TUiScale): TSettingsLayout {
  const content = pageContent(ui);

  return settingsLayout(ui, content, content.width);
}

export function pauseSettingsLayout(ui: TUiScale): TSettingsLayout {
  return ui.formFactor === EFormFactor.Phone ? phoneSettingsLayout(ui) : desktopPauseSettings(ui);
}
