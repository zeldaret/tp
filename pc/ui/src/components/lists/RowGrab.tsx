import { useRef } from "react";
import type { CrPointerEvent } from "@getcreact/creact";
import { useUiScale } from "@/hooks";
import "./rowGrab.css";

type TGrab = {
  startY: number;
  startIndex: number;
  dragging: boolean;
};

export interface IRowGrabProps {
  width: number;
  height: number;
  index: number;
  pitch: number;
  onDragStart: () => void;
  onDragTo: (index: number) => void;
  onDragEnd: () => void;
}

export function RowGrab({ width, height, index, pitch, onDragStart, onDragTo, onDragEnd }: IRowGrabProps) {
  const { px } = useUiScale();
  const grab = useRef<TGrab | null>(null);
  const dragThreshold = px(8);

  const pointerDown = (event: CrPointerEvent): void => {
    grab.current = { startY: event.y, startIndex: index, dragging: false };
  };

  const pointerMove = (event: CrPointerEvent): void => {
    const current = grab.current;
    if (!current) return;

    const offset = event.y - current.startY;
    if (!current.dragging) {
      if (Math.abs(offset) < dragThreshold) return;
      current.dragging = true;
      onDragStart();
    }
    onDragTo(current.startIndex + Math.round(offset / pitch));
  };

  const pointerUp = (): void => {
    if (grab.current?.dragging) onDragEnd();
    grab.current = null;
  };

  return <box className="rowGrab" style={{ width, height }} onPointerDown={pointerDown} onPointerMove={pointerMove} onPointerUp={pointerUp} />;
}
