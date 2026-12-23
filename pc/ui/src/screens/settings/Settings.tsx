import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import { ERoute } from "@/types/router";
import { useMenuKeys, useSettings, useUiScale, useUiSound } from "@/hooks";
import { useMenuMusic } from "@/hooks/mainMenu";
import { useSettingsFocus } from "@/hooks/settings/useSettingsFocus";
import { MenuLayout } from "@/layouts/menu/MenuLayout";
import { useRouter } from "@/router/routerContext";
import { pageContent } from "@/engine/boxes";
import { ControlsScreen } from "@/parts/controls/ControlsScreen";
import { PageFrame } from "@/components/page/PageFrame";
import { EmptyState } from "@/components/panels/EmptyState";
import { menuSettingsLayout } from "@/parts/settings/menuSettingsLayout";
import { SettingConfirm } from "@/parts/settings/SettingConfirm";
import { SettingsBrowser } from "@/parts/settings/SettingsBrowser";
import { SettingsDetail } from "@/parts/settings/SettingsDetail";
import { SettingsPeek } from "@/parts/settings/SettingsPeek";
import { settingHint } from "@/utils/settings/settingHint";
import { withoutFreecam } from "@/utils/settings/freecamSettings";

const legend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Change" },
  { key: EMenuKey.Back, label: "Back" },
];

export function Settings() {
  const router = useRouter();
  const sound = useUiSound();
  const ui = useUiScale();
  const settings = withoutFreecam(useSettings());
  const focus = useSettingsFocus(settings);
  const { category, focusedItem, controls } = focus;
  const layout = menuSettingsLayout(ui);
  const { pending, shownValues } = focus.confirm;
  const hint = layout.detail ? undefined : (settingHint(focusedItem) ?? category?.description);

  useMenuMusic(false);

  useMenuKeys(true, (key) => {
    if (key !== EMenuKey.Back) {
      focus.handleKey(key);
      return;
    }

    sound.click();
    focus.confirm.leave(() => router.replace(ERoute.MainMenu));
  });

  return (
    <MenuLayout intro={false}>
      <SettingsPeek layout={layout.browser} settings={settings} focus={focus}>
        <PageFrame title={controls?.label ?? "Settings"} hint={controls ? undefined : hint} legend={legend}>
          {settings.schema && !category && (
            <EmptyState box={pageContent(ui)} title="No Settings Available" body="The game did not report any settings this menu can change" />
          )}
          {controls ? (
            <ControlsScreen controls={controls} values={settings.values} onSet={settings.set} onClose={focus.closeControls} />
          ) : (
            <SettingsBrowser layout={layout.browser} focus={focus} />
          )}
          {!controls && category && layout.detail && (
            <SettingsDetail box={layout.detail} category={category} item={focusedItem} value={focusedItem ? shownValues[focusedItem.id] : undefined} />
          )}
        </PageFrame>
      </SettingsPeek>
      {pending && <SettingConfirm label={pending.item.label} onKeep={focus.confirm.keep} onRevert={focus.confirm.revert} />}
    </MenuLayout>
  );
}
