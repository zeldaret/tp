import { useFreecamState } from "@/hooks";
import "./freecam.css";

export interface IFreecamPositionProps {
  font: number;
}

export function FreecamPosition({ font }: IFreecamPositionProps) {
  const state = useFreecamState();

  return (
    <text className="freecamPosition" style={{ left: 0, top: 0, fontSize: font }}>
      {`${state.x}, ${state.y}, ${state.z}`}
    </text>
  );
}
