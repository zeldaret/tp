import type { TBox } from "@/types/layout";
import { useMapLoader } from "@/hooks/mapLoader/useMapLoader";
import { currentLabel } from "@/utils/mapLoader/currentLabel";
import "./mapNotice.css";

export interface IMapNoticeProps {
  box: TBox;
  font: number;
}

export function MapNotice({ box, font }: IMapNoticeProps) {
  const { current } = useMapLoader();

  return (
    <box className="mapNotice" style={box}>
      <text className="mapNoticeWarning" style={{ fontSize: font }}>
        Loading a stage or cutscene may break your game
      </text>
      <text className="mapNoticeCurrent" style={{ fontSize: font }}>
        {currentLabel(current)}
      </text>
    </box>
  );
}
