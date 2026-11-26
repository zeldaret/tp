import { useUiSound } from "@/hooks";
import "./mapStepper.css";

export interface IMapStepperProps {
  label: string;
  value: number;
  size: number;
  font: number;
  onStep: (delta: number) => void;
}

export function MapStepper({ label, value, size, font, onStep }: IMapStepperProps) {
  const sound = useUiSound();

  const step = (delta: number): void => {
    sound.click();
    onStep(delta);
  };

  return (
    <box className="mapStepper">
      <text className="mapStepperLabel" style={{ fontSize: font }}>
        {label}
      </text>
      <box className="mapStepperButton" style={{ width: size, height: size }} onClick={() => step(-1)}>
        <text className="mapStepperGlyph" style={{ fontSize: font }}>
          −
        </text>
      </box>
      <text className="mapStepperValue" style={{ fontSize: font, minWidth: size }}>
        {value}
      </text>
      <box className="mapStepperButton" style={{ width: size, height: size }} onClick={() => step(1)}>
        <text className="mapStepperGlyph" style={{ fontSize: font }}>
          +
        </text>
      </box>
    </box>
  );
}
