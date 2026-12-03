import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import { EDispatchType } from "@/types/bridge";
import { useMenuKeys, useSettings, useUiSound } from "@/hooks";
import { useSettingsFocus } from "@/hooks/settings/useSettingsFocus";
import { useAppBridge } from "@/bridge/useAppBridge";
import { OverlayLayout } from "@/layouts/overlay/OverlayLayout";
import { PageLegend } from "@/components/page/PageLegend";
import { FreecamPanel } from "@/components/freecam/FreecamPanel";
import { settingHint } from "@/utils/settings/settingHint";
import { freecamSettings } from "@/utils/settings/freecamSettings";

const legend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Change" },
  { key: EMenuKey.Back, label: "Fly" },
  { key: EMenuKey.Extra, label: "Turn off" },
];

export function FreecamMenu() {
  const bridge = useAppBridge();
  const sound = useUiSound();
  const settings = freecamSettings(useSettings());
  const focus = useSettingsFocus(settings);

  useMenuKeys(true, (key) => {
    if (key === EMenuKey.Back) {
      sound.click();
      bridge.dispatch({ type: EDispatchType.GameResume });
    } else if (key === EMenuKey.Extra) {
      sound.click();
      bridge.dispatch({ type: EDispatchType.FreecamSet, enabled: false });
      bridge.dispatch({ type: EDispatchType.GameResume });
    } else {
      focus.handleKey(key);
    }
  });

  return (
    <OverlayLayout clear>
      <PageLegend entries={legend} />
      <FreecamPanel settings={settings} focus={focus} hint={settingHint(focus.focusedItem) ?? ""} />
    </OverlayLayout>
  );
}
