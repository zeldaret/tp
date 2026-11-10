import { ESettingKind, ESettingsZone } from "@/types/settings";
import type { TSettings, TSettingsFocus, TSettingsLayout } from "@/types/settings";
import { List } from "@/components/lists/List";
import { Panel } from "@/components/panels/Panel";
import { SettingHeader } from "./SettingHeader";
import { SettingRow } from "./SettingRow";
import { SettingsTabs } from "./SettingsTabs";

export interface ISettingsBrowserProps {
  layout: TSettingsLayout;
  settings: TSettings;
  focus: TSettingsFocus;
}

export function SettingsBrowser({ layout, settings, focus }: ISettingsBrowserProps) {
  const { category } = focus;
  if (!category) return null;

  return (
    <>
      <SettingsTabs
        box={layout.tabs}
        font={layout.tabFont}
        categories={focus.categories}
        selectedIndex={focus.categoryIndex}
        focused={focus.zone === ESettingsZone.Tabs}
        onSelect={focus.selectTab}
      />
      <Panel box={layout.list}>
        <List key={category.label} box={layout.listBody} gap={layout.rowGap}>
          {(rowWidth, view) =>
            category.items.map((item, index) => {
              if (item.kind === ESettingKind.Header) {
                return <SettingHeader key={`header:${item.label}`} width={rowWidth} height={layout.headerHeight} font={layout.headerFont} label={item.label} />;
              }

              const selected = focus.zone === ESettingsZone.Rows && focus.rowIndex === index;

              return (
                <SettingRow
                  key={item.id}
                  item={item}
                  value={settings.values[item.id]}
                  width={rowWidth}
                  height={layout.rowHeight}
                  font={layout.rowFont}
                  selected={selected}
                  followed={focus.followFocus && selected}
                  view={view}
                  onHover={() => focus.hoverRow(index)}
                  onChange={(value) => focus.change(item.id, value)}
                />
              );
            })
          }
        </List>
      </Panel>
    </>
  );
}
