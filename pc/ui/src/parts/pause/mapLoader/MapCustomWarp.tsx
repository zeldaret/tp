import type { TMapLoaderLayout } from "@/types/mapLoader";
import { FrameButton } from "@/components/buttons/FrameButton";
import { useMapLoader } from "@/hooks/mapLoader/useMapLoader";
import { MapStepper } from "./MapStepper";
import { customWarpFields } from "./customWarpFields";
import "./mapFooter.css";

export interface IMapCustomWarpProps {
  layout: TMapLoaderLayout;
}

export function MapCustomWarp({ layout }: IMapCustomWarpProps) {
  const { stages, rooms } = useMapLoader();
  const infoClass = layout.stepperVertical ? "mapFooterInfo mapFooterSteppers" : layout.stacked ? "mapFooterInfo mapFooterInfoStacked" : "mapFooterInfo";

  return (
    <box className={layout.stacked ? "mapFooter mapFooterStacked" : "mapFooter"} style={layout.footer}>
      <box className={infoClass} style={{ gap: layout.stepperGap }}>
        {customWarpFields.map(({ field, label }) => (
          <MapStepper
            key={field}
            label={label}
            value={rooms.target[field]}
            width={layout.stepperWidth}
            height={layout.stepperHeight}
            font={layout.stepperFont}
            stretch={layout.stacked}
            vertical={layout.stepperVertical}
            labelHeight={layout.stepperLabelHeight}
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
