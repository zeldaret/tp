import { FrameButton } from "@/components/buttons/FrameButton";
import "./detailsButton.css";

export interface IDetailsButtonProps {
  width: number;
  height: number;
  font: number;
  top: number;
  right: number;
  selected: boolean;
  onHover: () => void;
  onPress: () => void;
}

export function DetailsButton({ width, height, font, top, right, selected, onHover, onPress }: IDetailsButtonProps) {
  return (
    <box className="detailsButton" style={{ top, right }} onClick={(event) => event.stopPropagation()}>
      <FrameButton width={width} height={height} font={font} label="DETAILS" selected={selected} onHover={onHover} onPress={onPress} />
    </box>
  );
}
