import { ESettingKind, ESettingsZone } from "@/types/settings";
import type { TSettings, TSettingsFocus, TValueItem } from "@/types/settings";
import { useUiScale } from "@/hooks";
import { List } from "@/components/lists/List";
import { Panel } from "@/components/panels/Panel";
import { FreecamPosition } from "./FreecamPosition";
import { SettingRow } from "@/parts/settings/SettingRow";
import { panelBody } from "@/utils/panels/panelBody";
import { panelPadding } from "@/utils/panels/panelPadding";
import "./freecam.css";

export interface IFreecamPanelProps {
  settings: TSettings;
  focus: TSettingsFocus | null;
  hint: string;
}

export function FreecamPanel({ settings, focus, hint }: IFreecamPanelProps) {
  const ui = useUiScale();
  const { px } = ui;
  const items = (settings.schema?.[0]?.items ?? []).filter((item): item is TValueItem => item.kind !== ESettingKind.Header);
  if (items.length === 0) return null;

  const rowHeight = px(40);
  const rowGap = px(4);
  const bleed = px(16);
  const textHeight = px(26);
  const width = px(460);
  const listHeight = items.length * rowHeight + (items.length - 1) * rowGap + bleed * 2;
  const pad = panelPadding(ui, true);
  const height = pad.top + textHeight + listHeight + textHeight + pad.pad;
  const box = { left: px(24), top: px(40), width, height };
  const body = panelBody(ui, box, true);
  const listBox = { left: 0, top: textHeight, width: body.width, height: listHeight };

  return (
    <>
      <Panel box={box} title="Freecam">
        <FreecamPosition />
        <List box={listBox} gap={rowGap}>
          {(rowWidth, view) =>
            items.map((item, index) => {
              const selected = focus !== null && focus.zone === ESettingsZone.Rows && focus.rowIndex === index;
              return (
                <SettingRow
                  key={item.id}
                  item={item}
                  value={settings.values[item.id]}
                  width={rowWidth}
                  height={rowHeight}
                  font={px(17)}
                  selected={selected}
                  followed={focus !== null && focus.followFocus && selected}
                  view={view}
                  onHover={() => focus?.hoverRow(index)}
                  onChange={(value) => (focus ? focus.change(item.id, value) : settings.set(item.id, value))}
                />
              );
            })
          }
        </List>
        <text className="freecamHint" style={{ left: 0, top: textHeight + listHeight + px(6), fontSize: px(15) }}>
          {hint}
        </text>
      </Panel>
    </>
  );
}
