import type { TMapLayer } from "@/types/mapLoader";
import { layerLabel } from "@/utils/mapLoader/layerLabel";
import "./mapLayerPill.css";

export interface IMapLayerPillProps {
  layer: TMapLayer;
  active: boolean;
  onPress: () => void;
}

export function MapLayerPill({ layer, active, onPress }: IMapLayerPillProps) {
  return (
    <box className={active ? "mapLayerPill mapLayerPillActive" : "mapLayerPill"} onClick={onPress}>
      <text className="mapLayerPillLabel">{layerLabel(layer)}</text>
    </box>
  );
}
