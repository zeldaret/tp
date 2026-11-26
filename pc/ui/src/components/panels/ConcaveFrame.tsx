import { concavePath } from "@/utils/math/concavePath";
import "./concaveFrame.css";

export interface IConcaveFrameProps {
  width: number;
  height: number;
  radius: number;
  fill: string;
  stroke: string;
  strokeWidth: number;
}

export function ConcaveFrame({ width, height, radius, fill, stroke, strokeWidth }: IConcaveFrameProps) {
  const half = strokeWidth / 2;

  return (
    <svg className="concaveFrame" viewBox={`0 0 ${width} ${height}`} style={{ width, height }}>
      <path d={concavePath(half, half, width - strokeWidth, height - strokeWidth, radius)} fill={fill} stroke={stroke} strokeWidth={strokeWidth} />
    </svg>
  );
}
