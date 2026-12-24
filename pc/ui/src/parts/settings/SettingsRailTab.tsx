import type { CrElement } from "@getcreact/creact";
import { useUiScale } from "@/hooks";
import { useScrollIntoView } from "@/hooks/lists/useScrollIntoView";
import { GoldFrameArcs } from "@/components/buttons/GoldFrameArcs";
import { GoldFrameSkin } from "@/components/buttons/GoldFrameSkin";
import "./settingsRailTab.css";

export interface ISettingsRailTabProps {
  label: string;
  width: number;
  height: number;
  font: number;
  selected: boolean;
  focused: boolean;
  view: CrElement | null;
  onSelect: () => void;
}

export function SettingsRailTab({ label, width, height, font, selected, focused, view, onSelect }: ISettingsRailTabProps) {
  const { scale, px } = useUiScale();
  const scrollRef = useScrollIntoView(selected, view);
  const frameScale = scale * 0.6;

  return (
    <box className="settingsRailTab" style={{ width, height, paddingLeft: px(28), paddingRight: px(20) }} onClick={onSelect} ref={scrollRef}>
      <GoldFrameSkin width={width} height={height} scale={frameScale} lit={selected} danger={false} slate={false} />
      <text className={selected ? "settingsRailTabLabel settingsRailTabLabelOn" : "settingsRailTabLabel"} style={{ fontSize: font }}>
        {label}
      </text>
      {selected && focused && <GoldFrameArcs scale={frameScale} color="#e8c15a" />}
    </box>
  );
}
