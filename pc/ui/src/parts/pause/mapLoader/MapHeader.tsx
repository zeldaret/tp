import type { TBox } from "@/types/layout";
import { useMapLoader } from "@/hooks/mapLoader/useMapLoader";
import { stageTitle } from "@/utils/mapLoader/stageTitle";
import "./mapHeader.css";

export interface IMapHeaderProps {
  box: TBox;
}

export function MapHeader({ box }: IMapHeaderProps) {
  const { live } = useMapLoader();

  return (
    <box className="mapHeader" style={box}>
      <text className="mapHeaderStage">{stageTitle(live)}</text>
      <text className="mapHeaderLive">Live: Room {live?.liveRoom ?? 0}</text>
    </box>
  );
}
