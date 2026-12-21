import type { CrPointerEvent } from "@getcreact/creact";
import { useUiScale } from "@/hooks";
import { ArrowDown } from "@/components/buttons/ArrowButton/ArrowDown";
import { ArrowUp } from "@/components/buttons/ArrowButton/ArrowUp";
import "./moveArrows.css";

export interface IMoveArrowsProps {
  left: number;
  rowHeight: number;
  canUp: boolean;
  canDown: boolean;
  onShift: (delta: number) => void;
}

export function MoveArrows({ left, rowHeight, canUp, canDown, onShift }: IMoveArrowsProps) {
  const { px } = useUiScale();
  const size = px(22);
  const arrowLeft = left - Math.round(size / 2);

  const shiftBy = (delta: number) => (event: CrPointerEvent) => {
    event.stopPropagation();
    onShift(delta);
  };

  return (
    <>
      {canUp && (
        <box className="moveArrow" style={{ left: arrowLeft, top: -size - px(2), width: size, height: size }} onClick={shiftBy(-1)}>
          <ArrowUp size={size} className="moveArrowUp" />
        </box>
      )}
      {canDown && (
        <box className="moveArrow" style={{ left: arrowLeft, top: rowHeight + px(2), width: size, height: size }} onClick={shiftBy(1)}>
          <ArrowDown size={size} className="moveArrowDown" />
        </box>
      )}
    </>
  );
}
