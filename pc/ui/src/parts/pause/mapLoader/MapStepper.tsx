import { useUiSound } from "@/hooks";
import "./mapStepper.css";

export interface IMapStepperProps {
  label: string;
  value: number;
  width: number;
  height: number;
  font: number;
  stretch?: boolean;
  vertical?: boolean;
  labelHeight?: number;
  onStep: (delta: number) => void;
}

export function MapStepper({ label, value, width, height, font, stretch = false, vertical = false, labelHeight = 0, onStep }: IMapStepperProps) {
  const sound = useUiSound();

  const step = (delta: number): void => {
    sound.click();
    onStep(delta);
  };

  if (vertical) {
    return (
      <box className="mapStepper mapStepperVertical" style={{ width }}>
        <box className="mapStepperButton" style={{ width, height }} onClick={() => step(1)}>
          <text className="mapStepperGlyph" style={{ fontSize: font }}>
            +
          </text>
        </box>
        <box className="mapStepperReadout" style={{ width, height: labelHeight }}>
          <text className="mapStepperLabel" style={{ fontSize: font }}>
            {label}
          </text>
          <text className="mapStepperValue" style={{ fontSize: font }}>
            {value}
          </text>
        </box>
        <box className="mapStepperButton" style={{ width, height }} onClick={() => step(-1)}>
          <text className="mapStepperGlyph" style={{ fontSize: font }}>
            −
          </text>
        </box>
      </box>
    );
  }

  return (
    <box className="mapStepper">
      <text className={stretch ? "mapStepperLabel mapStepperLabelGrow" : "mapStepperLabel"} style={{ fontSize: font }}>
        {label}
      </text>
      <box className="mapStepperButton" style={{ width, height }} onClick={() => step(-1)}>
        <text className="mapStepperGlyph" style={{ fontSize: font }}>
          −
        </text>
      </box>
      <text className="mapStepperValue" style={{ fontSize: font, minWidth: width }}>
        {value}
      </text>
      <box className="mapStepperButton" style={{ width, height }} onClick={() => step(1)}>
        <text className="mapStepperGlyph" style={{ fontSize: font }}>
          +
        </text>
      </box>
    </box>
  );
}
