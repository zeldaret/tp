import { ESettingKind, ESettingsNav, ESettingsZone } from "@/types/settings";
import type { TSettings, TSettingsFocus, TSettingsLayout } from "@/types/settings";
import { List } from "@/components/lists/List";
import { Panel } from "@/components/panels/Panel";
import { TabBar } from "@/components/tabs/TabBar";
import { SettingHeader } from "./SettingHeader";
import { SettingRow } from "./SettingRow";
import { SettingsRail } from "./SettingsRail";

export interface ISettingsBrowserProps {
  layout: TSettingsLayout;
  settings: TSettings;
  focus: TSettingsFocus;
}

export function SettingsBrowser({ layout, settings, focus }: ISettingsBrowserProps) {
  const { category } = focus;
  const { nav } = layout;
  if (!category) return null;

  const labels = focus.categories.map((category) => category.label);
  const tabsFocused = focus.zone === ESettingsZone.Tabs;

  return (
    <>
      {nav.kind === ESettingsNav.Rail ? (
        <SettingsRail layout={nav} labels={labels} selectedIndex={focus.categoryIndex} focused={tabsFocused} onSelect={focus.selectTab} />
      ) : (
        <TabBar box={nav.box} font={nav.font} labels={labels} selectedIndex={focus.categoryIndex} focused={tabsFocused} onSelect={focus.selectTab} />
      )}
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
                  onChange={(value) => focus.change(item, value)}
                  onDrag={(dragging) => focus.peek.drag(item, dragging)}
                  anchorRef={selected ? focus.peek.anchor : undefined}
                />
              );
            })
          }
        </List>
      </Panel>
    </>
  );
}
