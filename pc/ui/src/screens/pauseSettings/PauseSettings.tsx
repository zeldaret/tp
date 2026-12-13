import { EFormFactor } from "@/types/engine";
import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import { ERoute } from "@/types/router";
import { useMenuKeys, useSettings, useUiScale, useUiSound } from "@/hooks";
import { useSettingsFocus } from "@/hooks/settings/useSettingsFocus";
import { OverlayLayout } from "@/layouts/overlay/OverlayLayout";
import { useRouter } from "@/router/routerContext";
import { PageFrame } from "@/components/page/PageFrame";
import { pauseSettingsLayout } from "@/parts/pauseSettings/pauseSettingsLayout";
import { SettingsBrowser } from "@/parts/settings/SettingsBrowser";
import { settingHint } from "@/utils/settings/settingHint";
import "./pauseSettings.css";

const legend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Change" },
  { key: EMenuKey.Back, label: "Back" },
];

export function PauseSettings() {
  const router = useRouter();
  const sound = useUiSound();
  const ui = useUiScale();
  const layout = pauseSettingsLayout(ui);
  const settings = useSettings();
  const focus = useSettingsFocus(settings);

  useMenuKeys(true, (key) => {
    if (key !== EMenuKey.Back) {
      focus.handleKey(key);
      return;
    }

    sound.click();
    router.replace(ERoute.Pause);
  });

  return (
    <OverlayLayout clear>
      <box className={ui.formFactor === EFormFactor.Phone ? "pauseSettingsShade pauseSettingsShadePhone" : "pauseSettingsShade"} />
      <PageFrame title="Settings" hint={settingHint(focus.focusedItem)} legend={legend}>
        <SettingsBrowser layout={layout} settings={settings} focus={focus} />
      </PageFrame>
    </OverlayLayout>
  );
}
