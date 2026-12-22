import { EMapZone } from "@/types/mapLoader";
import type { TMapLoaderLayout, TMapNavigation } from "@/types/mapLoader";
import { FrameButton } from "@/components/buttons/FrameButton";
import { useMapLoader } from "@/hooks/mapLoader/useMapLoader";
import { MapStepper } from "./MapStepper";
import { customWarpFields } from "./customWarpFields";
import "./mapFooter.css";

export interface IMapCustomWarpProps {
  layout: TMapLoaderLayout;
  navigation: TMapNavigation;
}

export function MapCustomWarp({ layout, navigation }: IMapCustomWarpProps) {
  const { stages, rooms } = useMapLoader();
  const { zone, footer } = navigation.focus;
  const focused = (index: number): boolean => zone === EMapZone.Footer && footer === index;
  const infoClass = layout.stepperVertical ? "mapFooterInfo mapFooterSteppers" : layout.stacked ? "mapFooterInfo mapFooterInfoStacked" : "mapFooterInfo";

  return (
    <box className={layout.stacked ? "mapFooter mapFooterStacked" : "mapFooter"} style={layout.footer}>
      <box className={infoClass} style={{ gap: layout.stepperGap }}>
        {customWarpFields.map(({ field, label }, index) => (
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
            focused={focused(index)}
            onStep={(delta) => rooms.step(field, delta)}
          />
        ))}
      </box>
      <FrameButton
        width={layout.buttonWidth}
        height={layout.buttonHeight}
        font={layout.font}
        label="Warp"
        selected={focused(customWarpFields.length)}
        disabled={!stages.selected}
        onPress={rooms.warp}
      />
    </box>
  );
}
