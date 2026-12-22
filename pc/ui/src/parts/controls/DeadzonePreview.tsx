import "./controls.css";

const gateBorder = 2;

export interface IDeadzonePreviewProps {
  size: number;
  x: number;
  y: number;
  deadzone: number;
}

function outputOf(x: number, y: number, deadzone: number): readonly [number, number] {
  const length = Math.hypot(x, y);
  if (length < deadzone || length === 0 || deadzone >= 1) return [0, 0];

  const scale = Math.min(1, (length - deadzone) / (1 - deadzone)) / length;

  return [x * scale, y * scale];
}

export function DeadzonePreview({ size, x, y, deadzone }: IDeadzonePreviewProps) {
  const inner = size - gateBorder * 2;
  const radius = inner / 2;
  const dot = size * 0.14;
  const length = Math.max(1, Math.hypot(x, y));
  const [outputX, outputY] = outputOf(x, y, deadzone);
  const at = (stickX: number, stickY: number, width: number) => ({
    left: radius + stickX * radius - width / 2,
    top: radius + stickY * radius - width / 2,
    width,
    height: width,
    borderRadius: width,
  });

  return (
    <box className="deadzoneGate" style={{ width: size, height: size, borderRadius: size, borderWidth: gateBorder }}>
      <box className="deadzoneZone" style={at(0, 0, Math.max(2, inner * deadzone))} />
      <box className="deadzoneRaw" style={at(x / length, y / length, dot)} />
      <box className="deadzoneOutput" style={at(outputX, outputY, dot * 0.7)} />
    </box>
  );
}
