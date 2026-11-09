import { useState } from "react";
import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import { ERoute } from "@/types/router";
import { ESettingKind, ESettingsZone } from "@/types/settings";
import type { TSettingValue } from "@/types/settings";
import { useMenuKeys, useSettings, useUiScale, useUiSound } from "@/hooks";
import { useMenuMusic } from "@/hooks/mainMenu";
import { MenuLayout } from "@/layouts/menu/MenuLayout";
import { useRouter } from "@/router/routerContext";
import { pageContent } from "@/engine/boxes";
import { List } from "@/components/lists/List";
import { PageFrame } from "@/components/page/PageFrame";
import { EmptyState } from "@/components/panels/EmptyState";
import { Panel } from "@/components/panels/Panel";
import { SettingHeader } from "@/parts/settings/SettingHeader";
import { SettingRow } from "@/parts/settings/SettingRow";
import { SettingsDetail } from "@/parts/settings/SettingsDetail";
import { settingsLayout } from "@/parts/settings/settingsLayout";
import { SettingsTabs } from "@/parts/settings/SettingsTabs";
import { nextRow } from "@/utils/settings/nextRow";
import { stepSetting } from "@/utils/settings/stepSetting";

const legend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Change" },
  { key: EMenuKey.Back, label: "Back" },
];

export function Settings() {
  const router = useRouter();
  const sound = useUiSound();
  const ui = useUiScale();
  const layout = settingsLayout(ui);
  const settings = useSettings();

  const [categoryIndex, setCategoryIndex] = useState(0);
  const [zone, setZone] = useState(ESettingsZone.Rows);
  const [row, setRow] = useState(-1);
  const [followFocus, setFollowFocus] = useState(false);

  useMenuMusic(false);

  const categories = settings.schema ?? [];
  const category = categories[categoryIndex] ?? categories[0];
  const items = category?.items ?? [];
  const rowIndex = row >= 0 ? row : nextRow(items, -1, 1);
  const rowItem = items[rowIndex];
  const focused = zone === ESettingsZone.Rows && rowItem?.kind !== ESettingKind.Header ? rowItem : undefined;

  const back = (): void => {
    sound.click();
    router.replace(ERoute.Menu);
  };

  const switchCategory = (index: number): void => {
    const next = (index + categories.length) % categories.length;
    if (next === categoryIndex) return;

    sound.hover();
    setCategoryIndex(next);
    setRow(-1);
  };

  const focusZone = (next: ESettingsZone): void => {
    if (next === zone) return;

    sound.hover();
    setZone(next);
  };

  const focusRow = (index: number): void => {
    if (zone === ESettingsZone.Rows && index === rowIndex) return;

    sound.hover();
    setZone(ESettingsZone.Rows);
    setRow(index);
  };

  const hoverRow = (index: number): void => {
    if (followFocus) setFollowFocus(false);
    focusRow(index);
  };

  const stepRow = (index: number): void => {
    setFollowFocus(true);
    focusRow(index);
  };

  const change = (id: string, value: TSettingValue): void => {
    sound.click();
    settings.set(id, value);
  };

  const stepFocused = (delta: number): void => {
    if (!focused) return;

    const next = stepSetting(focused, settings.values[focused.id], delta);
    if (next !== undefined && next !== settings.values[focused.id]) change(focused.id, next);
  };

  const tabsKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Left) switchCategory(categoryIndex - 1);
    else if (key === EMenuKey.Right) switchCategory(categoryIndex + 1);
    else if (key === EMenuKey.Down || key === EMenuKey.Confirm) focusZone(ESettingsZone.Rows);
  };

  const rowsKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Up) {
      const previous = nextRow(items, rowIndex, -1);
      if (previous < 0) focusZone(ESettingsZone.Tabs);
      else stepRow(previous);
    } else if (key === EMenuKey.Down) {
      const following = nextRow(items, rowIndex, 1);
      if (following >= 0) stepRow(following);
    } else if (key === EMenuKey.Left) stepFocused(-1);
    else if (key === EMenuKey.Right) stepFocused(1);
    else if (key === EMenuKey.Confirm && focused?.kind !== ESettingKind.Slider) stepFocused(1);
  };

  useMenuKeys(true, (key) => {
    if (key === EMenuKey.Back) back();
    else if (key === EMenuKey.Prev) switchCategory(categoryIndex - 1);
    else if (key === EMenuKey.Next) switchCategory(categoryIndex + 1);
    else if (zone === ESettingsZone.Tabs) tabsKey(key);
    else rowsKey(key);
  });

  return (
    <MenuLayout intro={false}>
      <PageFrame title="Settings" legend={legend}>
        {settings.schema && !category && (
          <EmptyState box={pageContent(ui)} title="No Settings Available" body="The game did not report any settings this menu can change" />
        )}
        {category && (
          <>
            <SettingsTabs
              box={layout.tabs}
              font={layout.tabFont}
              categories={categories}
              selectedIndex={categoryIndex}
              focused={zone === ESettingsZone.Tabs}
              onSelect={(index) => {
                switchCategory(index);
                setZone(ESettingsZone.Tabs);
              }}
            />
            <Panel box={layout.list}>
              <List key={category.label} box={layout.listBody} gap={layout.rowGap}>
                {(rowWidth, view) =>
                  items.map((item, index) =>
                    item.kind === ESettingKind.Header ? (
                      <SettingHeader key={item.label} width={rowWidth} height={layout.headerHeight} font={layout.headerFont} label={item.label} />
                    ) : (
                      <SettingRow
                        key={item.id}
                        item={item}
                        value={settings.values[item.id]}
                        width={rowWidth}
                        height={layout.rowHeight}
                        font={layout.rowFont}
                        selected={zone === ESettingsZone.Rows && rowIndex === index}
                        followed={followFocus && zone === ESettingsZone.Rows && rowIndex === index}
                        view={view}
                        onHover={() => hoverRow(index)}
                        onChange={(value) => change(item.id, value)}
                      />
                    ),
                  )
                }
              </List>
            </Panel>
            <SettingsDetail box={layout.detail} category={category} item={focused} value={focused ? settings.values[focused.id] : undefined} />
          </>
        )}
      </PageFrame>
    </MenuLayout>
  );
}
