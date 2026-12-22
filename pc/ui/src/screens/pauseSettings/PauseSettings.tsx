import { EFormFactor } from "@/types/engine";
import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import { ERoute } from "@/types/router";
import { useMenuKeys, useSettings, useUiScale, useUiSound } from "@/hooks";
import { useSettingsFocus } from "@/hooks/settings/useSettingsFocus";
import { OverlayLayout } from "@/layouts/overlay/OverlayLayout";
import { useRouter } from "@/router/routerContext";
import { ControlsScreen } from "@/parts/controls/ControlsScreen";
import { PageFrame } from "@/components/page/PageFrame";
import { pauseSettingsLayout } from "@/parts/pauseSettings/pauseSettingsLayout";
import { SettingConfirm } from "@/parts/settings/SettingConfirm";
import { SettingsBrowser } from "@/parts/settings/SettingsBrowser";
import { SettingsPeek } from "@/parts/settings/SettingsPeek";
import { settingHint } from "@/utils/settings/settingHint";
import { withoutFreecam } from "@/utils/settings/freecamSettings";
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
  const settings = withoutFreecam(useSettings());
  const focus = useSettingsFocus(settings);
  const { pending } = focus.confirm;

  useMenuKeys(true, (key) => {
    if (key !== EMenuKey.Back) {
      focus.handleKey(key);
      return;
    }

    sound.click();
    focus.confirm.leave(() => router.replace(ERoute.Pause));
  });

  return (
    <OverlayLayout clear>
      <SettingsPeek layout={layout} settings={settings} focus={focus}>
        <box className={ui.formFactor === EFormFactor.Phone ? "pauseSettingsShade pauseSettingsShadePhone" : "pauseSettingsShade"} />
        <PageFrame title={focus.controls?.label ?? "Settings"} hint={focus.controls ? undefined : settingHint(focus.focusedItem)} legend={legend}>
          {focus.controls ? (
            <ControlsScreen controls={focus.controls} values={settings.values} onSet={settings.set} onClose={focus.closeControls} />
          ) : (
            <SettingsBrowser layout={layout} focus={focus} />
          )}
        </PageFrame>
      </SettingsPeek>
      {pending && <SettingConfirm label={pending.item.label} onKeep={focus.confirm.keep} onRevert={focus.confirm.revert} />}
    </OverlayLayout>
  );
}
