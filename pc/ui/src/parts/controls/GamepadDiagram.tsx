import { gamepadShapes, gamepadViewBox } from "./gamepadShapes";

export interface IGamepadDiagramProps {
  width: number;
  action: number;
}

export function GamepadDiagram({ width, action }: IGamepadDiagramProps) {
  const { x, y, height } = gamepadViewBox;

  return (
    <svg viewBox={`${x} ${y} ${gamepadViewBox.width} ${height}`} style={{ width, height: (width * height) / gamepadViewBox.width }}>
      {gamepadShapes(action).map((shape, index) => (
        <path key={index} d={shape.d} fill={shape.fill} stroke={shape.stroke} strokeWidth={shape.strokeWidth} strokeLinejoin="round" />
      ))}
    </svg>
  );
}
