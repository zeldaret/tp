import { useFreecamState } from "@/hooks";
import { useUiScale } from "@/hooks";
import "./freecam.css";

export function FreecamPosition() {
  const { px } = useUiScale();
  const state = useFreecamState();

  return (
    <text className="freecamPosition" style={{ left: 0, top: 0, fontSize: px(17) }}>
      {`${state.x}, ${state.y}, ${state.z}`}
    </text>
  );
}
