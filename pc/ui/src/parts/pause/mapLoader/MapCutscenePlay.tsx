import type { TMapLoaderLayout } from "@/types/mapLoader";
import { FrameButton } from "@/components/buttons/FrameButton";
import { useMapLoader } from "@/hooks/mapLoader/useMapLoader";
import "./mapFooter.css";

export interface IMapCutscenePlayProps {
  layout: TMapLoaderLayout;
}

export function MapCutscenePlay({ layout }: IMapCutscenePlayProps) {
  const { cutscenes } = useMapLoader();

  return (
    <box className={layout.stacked ? "mapFooter mapFooterStacked" : "mapFooter"} style={layout.footer}>
      <box className={layout.stacked ? "mapFooterInfo mapFooterInfoStacked" : "mapFooterInfo"}>
        <text className={layout.stacked ? "mapFooterLabel mapFooterLabelWrap" : "mapFooterLabel"} style={{ fontSize: layout.font }}>
          {cutscenes.selected?.label ?? ""}
        </text>
      </box>
      <FrameButton
        width={layout.buttonWidth}
        height={layout.buttonHeight}
        font={layout.font}
        label="Play"
        selected={false}
        disabled={!cutscenes.selected}
        onPress={cutscenes.play}
      />
    </box>
  );
}
