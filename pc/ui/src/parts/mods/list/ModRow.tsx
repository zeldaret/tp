import { useRef } from "react";
import type { CrNodeHandle, CrPointerEvent } from "creact";
import type { TMod } from "@/types/mods";
import { useUiScale } from "@/hooks";
import { useScrollIntoView } from "@/hooks/lists/useScrollIntoView";
import { ArrowDown } from "@/components/buttons/ArrowButton/ArrowDown";
import { ArrowUp } from "@/components/buttons/ArrowButton/ArrowUp";
import { GoldSlab } from "@/components/buttons/GoldSlab";
import { RowToggle } from "@/components/buttons/RowToggle";
import { ModTag } from "./ModTag";
import "./modRow.css";

type TGrab = {
  startY: number;
  startIndex: number;
  dragging: boolean;
};

export interface IModRowProps {
  mod: TMod;
  index: number;
  width: number;
  height: number;
  pitch: number;
  font: number;
  selected: boolean;
  picked: boolean;
  moving: boolean;
  dim: boolean;
  canUp: boolean;
  canDown: boolean;
  view: CrNodeHandle | null;
  onHover: () => void;
  onPress: () => void;
  onToggle: () => void;
  onShift: (delta: number) => void;
  onDragStart: () => void;
  onDragTo: (index: number) => void;
  onDragEnd: () => void;
}

export function ModRow({
  mod,
  index,
  width,
  height,
  pitch,
  font,
  selected,
  picked,
  moving,
  dim,
  canUp,
  canDown,
  view,
  onHover,
  onPress,
  onToggle,
  onShift,
  onDragStart,
  onDragTo,
  onDragEnd,
}: IModRowProps) {
  const { px } = useUiScale();
  const scrollRef = useScrollIntoView(selected, view);
  const grab = useRef<TGrab | null>(null);
  const lit = selected || picked;
  const pad = px(16);
  const orderWidth = px(60);
  const arrow = px(22);
  const arrowLeft = pad + Math.round((orderWidth - arrow) / 2);
  const dragThreshold = px(8);
  const small = Math.round(font * 0.64);
  const toggleWidth = px(116);
  const toggleHeight = Math.round(Math.min(px(44), height * 0.46));

  const nameClass = lit ? "modRowName modRowNameOn" : mod.enabled ? "modRowName" : "modRowName modRowNameOff";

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

  const shiftBy = (delta: number) => (event: CrPointerEvent) => {
    event.stopPropagation();
    onShift(delta);
  };

  return (
    <box className={moving ? "modRow modRowMoving" : "modRow"} style={{ width, height, opacity: dim ? 0.35 : 1 }} ref={scrollRef}>
      <GoldSlab width={width} height={height} selected={lit} pressed={false} delay={0} frameScale={0.8} onHover={onHover} onPress={onPress}>
        <box className="modRowBody" style={{ width, height, paddingLeft: pad, paddingRight: pad }}>
          <box className="modRowOrder" style={{ width: orderWidth, height }}>
            <text className={lit ? "modRowOrderNum modRowOrderNumOn" : "modRowOrderNum"} style={{ fontSize: Math.round(font * 1.5) }}>
              {String(index + 1)}
            </text>
          </box>
          <box className="modRowDivider" style={{ height: Math.round(height * 0.62), marginLeft: px(10), marginRight: px(18) }} />
          <box className="modRowText">
            <text className={nameClass} style={{ fontSize: font }}>
              {mod.name}
            </text>
            <box className="modRowSub" style={{ marginTop: px(5) }}>
              <text className="modRowAuthor" style={{ fontSize: small, marginRight: px(12) }}>
                {`by ${mod.author}`}
              </text>
              <text className="modRowVersion" style={{ fontSize: Math.round(small * 0.92), marginRight: px(12) }}>
                {`v${mod.version}`}
              </text>
              <ModTag kind={mod.kind} font={Math.round(font * 0.5)} />
            </box>
          </box>
          <box style={{ width: toggleWidth, height: toggleHeight }} />
        </box>
        <box className="modRowGrab" style={{ width, height }} onPointerDown={pointerDown} onPointerMove={pointerMove} onPointerUp={pointerUp} />
        <box className="modRowToggle" style={{ top: Math.round((height - toggleHeight) / 2), right: pad }}>
          <RowToggle value={mod.enabled} width={toggleWidth} height={toggleHeight} font={Math.round(font * 0.84)} lit={selected && !picked} onToggle={onToggle} />
        </box>
      </GoldSlab>
      {moving && canUp && (
        <box className="modRowArrow" style={{ left: arrowLeft, top: -arrow - px(2), width: arrow, height: arrow }} onClick={shiftBy(-1)}>
          <ArrowUp size={arrow} className="modRowArrowUp" />
        </box>
      )}
      {moving && canDown && (
        <box className="modRowArrow" style={{ left: arrowLeft, top: height + px(2), width: arrow, height: arrow }} onClick={shiftBy(1)}>
          <ArrowDown size={arrow} className="modRowArrowDown" />
        </box>
      )}
    </box>
  );
}
