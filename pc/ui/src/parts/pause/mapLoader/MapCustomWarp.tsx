import type { TMapLoaderLayout } from "@/types/mapLoader";
import { useUiScale } from "@/hooks";
import { FrameButton } from "@/components/buttons/FrameButton";
import { useMapLoader } from "@/hooks/mapLoader/useMapLoader";
import { MapStepper } from "./MapStepper";
import { customWarpFields } from "./customWarpFields";
import "./mapFooter.css";

export interface IMapCustomWarpProps {
  layout: TMapLoaderLayout;
}

export function MapCustomWarp({ layout }: IMapCustomWarpProps) {
  const { px } = useUiScale();
  const { stages, rooms } = useMapLoader();

  return (
    <box className="mapFooter" style={layout.footer}>
      <box className="mapFooterInfo" style={{ gap: px(28) }}>
        {customWarpFields.map(({ field, label }) => (
          <MapStepper
            key={field}
            label={label}
            value={rooms.target[field]}
            size={px(30)}
            font={Math.round(layout.font * 0.9)}
            onStep={(delta) => rooms.step(field, delta)}
          />
        ))}
      </box>
      <FrameButton
        width={layout.buttonWidth}
        height={layout.buttonHeight}
        font={layout.font}
        label="Warp"
        selected={false}
        disabled={!stages.selected}
        onPress={rooms.warp}
      />
    </box>
  );
}
