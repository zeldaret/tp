import type { TMapStage } from "@/types/mapLoader";
import "./mapStageRow.css";

export interface IMapStageRowProps {
  stage: TMapStage;
  width: number;
  selected: boolean;
  onPress: () => void;
}

export function MapStageRow({ stage, width, selected, onPress }: IMapStageRowProps) {
  return (
    <box className={selected ? "mapStageRow mapStageRowActive" : "mapStageRow"} style={{ width }} onClick={onPress}>
      <text className="mapStageRowId">{stage.id}</text>
      <text className="mapStageRowName">{stage.name}</text>
    </box>
  );
}
