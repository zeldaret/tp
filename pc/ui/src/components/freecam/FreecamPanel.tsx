import { ESettingKind, ESettingsZone } from "@/types/settings";
import type { TSettings, TSettingsFocus, TValueItem } from "@/types/settings";
import { useUiScale } from "@/hooks";
import { FrameButton } from "@/components/buttons/FrameButton";
import { List } from "@/components/lists/List";
import { Panel } from "@/components/panels/Panel";
import { SettingRow } from "@/parts/settings/SettingRow";
import { freecamLayout } from "@/parts/freecam/freecamLayout";
import { FreecamActions } from "./FreecamActions";
import { FreecamPosition } from "./FreecamPosition";
import "./freecam.css";

export interface IFreecamPanelProps {
  settings: TSettings;
  hint: string;
  focus?: TSettingsFocus;
  onFly?: () => void;
  onTurnOff?: () => void;
  onSettings?: () => void;
}

export function FreecamPanel({ settings, focus, hint, onFly, onTurnOff, onSettings }: IFreecamPanelProps) {
  const ui = useUiScale();
  const items = (settings.schema?.[0]?.items ?? []).filter((item): item is TValueItem => item.kind !== ESettingKind.Header);
  if (items.length === 0) return null;

  const layout = freecamLayout(ui, items.length, focus !== undefined);
  const settingsButton = onSettings ? layout.settingsButton : null;

  return (
    <Panel box={layout.panel} title="Freecam">
      <FreecamPosition font={layout.positionFont} />
      <List box={layout.list} gap={layout.rowGap}>
        {(rowWidth, view) =>
          items.map((item, index) => {
            const selected = focus?.zone === ESettingsZone.Rows && focus.rowIndex === index;
            return (
              <SettingRow
                key={item.id}
                item={item}
                value={settings.values[item.id]}
                width={rowWidth}
                height={layout.rowHeight}
                font={layout.rowFont}
                selected={selected}
                followed={Boolean(focus?.followFocus) && selected}
                view={view}
                onHover={() => focus?.hoverRow(index)}
                onChange={(value) => (focus ? focus.change(item.id, value) : settings.set(item.id, value))}
              />
            );
          })
        }
      </List>
      {settingsButton && onSettings ? (
        <box className="freecamSettings" style={{ left: settingsButton.left, top: settingsButton.top, width: settingsButton.width, height: settingsButton.height }}>
          <FrameButton width={settingsButton.width} height={settingsButton.height} font={layout.settingsFont} label="Settings" selected={false} onPress={onSettings} />
        </box>
      ) : (
        <text className="freecamHint" style={{ left: 0, top: layout.hintTop, fontSize: layout.hintFont }}>
          {hint}
        </text>
      )}
      {layout.actions && onFly && onTurnOff && (
        <FreecamActions box={layout.actions} gap={layout.actionGap} font={layout.actionFont} onFly={onFly} onTurnOff={onTurnOff} />
      )}
    </Panel>
  );
}
