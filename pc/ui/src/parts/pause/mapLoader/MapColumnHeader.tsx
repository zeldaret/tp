import type { TBox } from "@/types/layout";
import "./mapColumnHeader.css";

export interface IMapColumnHeaderProps {
  box: TBox;
  title: string;
  count: string;
}

export function MapColumnHeader({ box, title, count }: IMapColumnHeaderProps) {
  return (
    <box className="mapColumnHeader" style={box}>
      <text className="mapColumnHeaderTitle">{title}</text>
      <text className="mapColumnHeaderCount">({count})</text>
    </box>
  );
}
