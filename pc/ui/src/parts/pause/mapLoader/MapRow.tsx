import type { CrElement } from "@getcreact/creact";
import { useUiScale, useUiSound } from "@/hooks";
import { useScrollIntoView } from "@/hooks/lists/useScrollIntoView";
import "./mapRow.css";

export interface IMapRowProps {
  width: number;
  height: number;
  font: number;
  detailFont: number;
  label: string;
  detail: string;
  selected: boolean;
  danger?: boolean;
  focused: boolean;
  view: CrElement | null;
  onPress: () => void;
}

export function MapRow({ width, height, font, detailFont, label, detail, selected, danger = false, focused, view, onPress }: IMapRowProps) {
  const { px } = useUiScale();
  const sound = useUiSound();
  const scrollRef = useScrollIntoView(selected, view);
  const labelClass = danger ? "mapRowLabel mapRowLabelDanger" : selected ? "mapRowLabel mapRowLabelOn" : "mapRowLabel";

  return (
    <box
      className="mapRow"
      ref={scrollRef}
      style={{ width, height, paddingLeft: px(14), paddingRight: px(14) }}
      onClick={() => {
        sound.click();
        onPress();
      }}
    >
      {selected && <box className="mapRowGlow" style={{ width, height, borderRadius: px(6) }} />}
      {selected && <box className="mapRowLine" style={{ top: height - 1, width }} />}
      {focused && <box className="mapRowFocus" style={{ width, height, borderRadius: px(6) }} />}
      <text className={labelClass} style={{ fontSize: font }}>
        {label}
      </text>
      <text className="mapRowDetail" style={{ fontSize: detailFont, marginLeft: px(12) }}>
        {detail}
      </text>
    </box>
  );
}
