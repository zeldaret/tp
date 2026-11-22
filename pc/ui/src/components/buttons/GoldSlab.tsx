import type { ReactNode } from "react";
import { useUiScale } from "@/hooks";
import { GoldFrameArcs } from "./GoldFrameArcs";
import { GoldFrameSkin } from "./GoldFrameSkin";
import "./goldSlab.css";

export interface IGoldSlabProps {
  width: number;
  height: number;
  selected: boolean;
  pressed: boolean;
  delay: number;
  danger?: boolean;
  slate?: boolean;
  frameScale?: number;
  onHover: () => void;
  onPress: () => void;
  children: ReactNode;
}

export function GoldSlab({
  width,
  height,
  selected,
  pressed,
  delay,
  danger = false,
  slate = false,
  frameScale = 1,
  onHover,
  onPress,
  children,
}: IGoldSlabProps) {
  const { scale } = useUiScale();
  const ornamentScale = scale * frameScale;

  return (
    <box
      className="goldSlabHit"
      style={{ width, height, animationDelay: `${delay}ms` }}
      onPointerEnter={onHover}
      onClick={onPress}
    >
      <box className={pressed ? "goldSlab goldSlabPress" : "goldSlab"} style={{ width, height }}>
        <GoldFrameSkin width={width} height={height} scale={ornamentScale} lit={selected} danger={danger} slate={slate} />
        {children}
      </box>
      {selected && <GoldFrameArcs scale={ornamentScale} color={danger ? "#d08a6c" : "#e8c15a"} />}
    </box>
  );
}
