import { EFrameCorner } from "@/types/goldFrame";

const corners: readonly EFrameCorner[] = [
  EFrameCorner.TopLeft,
  EFrameCorner.TopRight,
  EFrameCorner.BottomLeft,
  EFrameCorner.BottomRight,
];

const VIEW = 24;
const PATH_INSET = 2;
const GAP = 5;

const arcPaths: Readonly<Record<EFrameCorner, string>> = {
  [EFrameCorner.TopLeft]: "M 2 18 L 2 10 A 8 8 0 0 0 10 2 L 18 2",
  [EFrameCorner.TopRight]: "M 6 2 L 14 2 A 8 8 0 0 0 22 10 L 22 18",
  [EFrameCorner.BottomLeft]: "M 2 6 L 2 14 A 8 8 0 0 1 10 22 L 18 22",
  [EFrameCorner.BottomRight]: "M 22 6 L 22 14 A 8 8 0 0 0 14 22 L 6 22",
};

const pulseClasses: Readonly<Record<EFrameCorner, string>> = {
  [EFrameCorner.TopLeft]: "goldFrameArc goldFrameArcPulseTopLeft",
  [EFrameCorner.TopRight]: "goldFrameArc goldFrameArcPulseTopRight",
  [EFrameCorner.BottomLeft]: "goldFrameArc goldFrameArcPulseBottomLeft",
  [EFrameCorner.BottomRight]: "goldFrameArc goldFrameArcPulseBottomRight",
};

function placeCorner(corner: EFrameCorner, offset: number) {
  const top = corner === EFrameCorner.TopLeft || corner === EFrameCorner.TopRight;
  const left = corner === EFrameCorner.TopLeft || corner === EFrameCorner.BottomLeft;

  return { ...(top ? { top: offset } : { bottom: offset }), ...(left ? { left: offset } : { right: offset }) };
}

export interface IGoldFrameArcsProps {
  scale: number;
  color: string;
}

export function GoldFrameArcs({ scale, color }: IGoldFrameArcsProps) {
  const size = Math.round(VIEW * scale);
  const offset = Math.round(-(GAP + PATH_INSET) * scale);
  const pulse = `${Math.max(1.5, 2.5 * scale)}px`;

  return (
    <box className="goldFrameArcs">
      {corners.map((corner) => (
        <box
          key={corner}
          className={pulseClasses[corner]}
          style={{ ...placeCorner(corner, offset), width: size, height: size, ["--arc-pulse" as string]: pulse }}
        >
          <svg
            viewBox={`0 0 ${VIEW} ${VIEW}`}
            style={{ width: size, height: size, filter: `drop-shadow(0 0 ${5 * scale}px rgba(240, 202, 80, 0.8))` }}
          >
            <path d={arcPaths[corner]} fill="none" stroke={color} strokeWidth={2.3} strokeLinecap="round" />
          </svg>
        </box>
      ))}
    </box>
  );
}
