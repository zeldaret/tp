import type { ReactNode } from "react";
import type { TSettings, TSettingsFocus, TSettingsLayout } from "@/types/settings";
import { useUiScale } from "@/hooks";
import { SettingRow } from "./SettingRow";
import "./settingsPeek.css";

export interface ISettingsPeekProps {
  layout: TSettingsLayout;
  settings: TSettings;
  focus: TSettingsFocus;
  children: ReactNode;
}

export function SettingsPeek({ layout, settings, focus, children }: ISettingsPeekProps) {
  const { px } = useUiScale();
  const { peek, confirm } = focus;
  const { item, rect } = peek;
  const bleed = px(12);
  const hidden = item !== undefined || confirm.pending?.item.preview === true;

  return (
    <>
      <box className={hidden ? "settingsPeek settingsPeekHidden" : "settingsPeek"}>{children}</box>
      {item && <box className="settingsPeekCatch" onClick={peek.hide} />}
      {item && rect && (
        <box className="settingsPeekRow" style={{ left: rect.x, top: rect.y, width: rect.w, height: rect.h }}>
          <box
            className="settingsPeekBacking"
            style={{ left: -bleed, top: -bleed, width: rect.w + bleed * 2, height: rect.h + bleed * 2, borderRadius: px(10) }}
          />
          <SettingRow
            item={item}
            value={settings.values[item.id]}
            width={rect.w}
            height={rect.h}
            font={layout.rowFont}
            selected
            followed={false}
            view={null}
            onHover={() => {}}
            onChange={(value) => focus.change(item, value)}
            onDrag={(dragging) => peek.drag(item, dragging)}
          />
        </box>
      )}
    </>
  );
}
