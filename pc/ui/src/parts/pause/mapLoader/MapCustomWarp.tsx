import type { TBox } from "@/types/layout";
import { useUiScale } from "@/hooks";
import { useMapLoader } from "@/hooks/mapLoader/useMapLoader";
import { MapStepper } from "./MapStepper";
import { MapWarpButton } from "./MapWarpButton";
import { customWarpFields } from "./customWarpFields";
import "./mapCustomWarp.css";

export interface IMapCustomWarpProps {
  box: TBox;
}

export function MapCustomWarp({ box }: IMapCustomWarpProps) {
  const { px } = useUiScale();
  const { custom } = useMapLoader();

  return (
    <box className="mapCustomWarp" style={box}>
      <box className="mapCustomWarpSteppers">
        {customWarpFields.map(({ field, label }) => (
          <MapStepper
            key={field}
            label={label}
            value={custom.target[field]}
            size={px(22)}
            onStep={(delta) => custom.step(field, delta)}
          />
        ))}
      </box>
      <MapWarpButton label="Custom Warp" height={px(30)} onPress={custom.warp} />
    </box>
  );
}
