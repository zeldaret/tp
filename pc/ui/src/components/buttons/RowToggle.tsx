import { useUiScale } from "@/hooks";
import { strokeWidth } from "@/engine/boxes";
import "./rowToggle.css";

export interface IRowToggleProps {
  value: boolean;
  width: number;
  height: number;
  font: number;
  lit: boolean;
  onToggle: () => void;
}

export function RowToggle({ value, width, height, font, lit, onToggle }: IRowToggleProps) {
  const { scale, px } = useUiScale();
  const lamp = Math.max(4, Math.round(height * 0.26));

  return (
    <box
      className={lit ? "rowToggle rowToggleLit" : "rowToggle"}
      style={{ width, height, borderWidth: lit ? strokeWidth(scale, 2) : 1, borderRadius: Math.max(2, px(5)) }}
      onClick={(event) => {
        event.stopPropagation();
        onToggle();
      }}
    >
      <box className="rowToggleSheen" style={{ height: Math.round(height * 0.48), borderRadius: Math.max(1, px(4)) }} />
      <box className={value ? "rowToggleLamp rowToggleLampOn" : "rowToggleLamp"} style={{ width: lamp, height: lamp, borderRadius: lamp, marginRight: px(10) }} />
      <text className={lit ? "rowToggleText rowToggleTextOn" : "rowToggleText"} style={{ fontSize: font }}>
        {value ? "On" : "Off"}
      </text>
    </box>
  );
}
