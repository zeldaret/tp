import { useUiScale } from "@/hooks";
import "./mapColumnHeader.css";

export interface IMapColumnHeaderProps {
  width: number;
  height: number;
  font: number;
  label: string;
}

export function MapColumnHeader({ width, height, font, label }: IMapColumnHeaderProps) {
  const { px } = useUiScale();

  return (
    <box className="mapColumnHeader" style={{ width, height, paddingLeft: px(10) }}>
      <text className="mapColumnHeaderLabel" style={{ fontSize: font, letterSpacing: px(2) }}>
        {label.toUpperCase()}
      </text>
    </box>
  );
}
