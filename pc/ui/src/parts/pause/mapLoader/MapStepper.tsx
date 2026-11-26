import "./mapStepper.css";

export interface IMapStepperProps {
  label: string;
  value: number;
  size: number;
  onStep: (delta: number) => void;
}

export function MapStepper({ label, value, size, onStep }: IMapStepperProps) {
  return (
    <box className="mapStepper">
      <text className="mapStepperLabel">{label}</text>
      <box className="mapStepperButton" style={{ width: size, height: size }} onClick={() => onStep(-1)}>
        <text className="mapStepperGlyph">−</text>
      </box>
      <text className="mapStepperValue">{value}</text>
      <box className="mapStepperButton" style={{ width: size, height: size }} onClick={() => onStep(1)}>
        <text className="mapStepperGlyph">+</text>
      </box>
    </box>
  );
}
