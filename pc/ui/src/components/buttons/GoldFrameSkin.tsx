import { useId } from "react";

const pad = 4;

function concavePath(x: number, y: number, w: number, h: number, r: number): string {
  return [
    `M ${x + r} ${y}`,
    `L ${x + w - r} ${y}`,
    `A ${r} ${r} 0 0 0 ${x + w} ${y + r}`,
    `L ${x + w} ${y + h - r}`,
    `A ${r} ${r} 0 0 0 ${x + w - r} ${y + h}`,
    `L ${x + r} ${y + h}`,
    `A ${r} ${r} 0 0 0 ${x} ${y + h - r}`,
    `L ${x} ${y + r}`,
    `A ${r} ${r} 0 0 0 ${x + r} ${y}`,
    "Z",
  ].join(" ");
}

function strokeWidth(scale: number, lit: boolean, slate: boolean): number {
  if (lit) return scale >= 0.9 ? 3 : 2;
  if (scale >= 1.4) return 2;

  return slate ? 2 : 1;
}

function strokeColor(lit: boolean, danger: boolean): string {
  if (danger) return lit ? "#e0957a" : "rgba(208, 138, 108, 0.5)";

  return lit ? "#e8c15a" : "rgba(214, 180, 96, 0.42)";
}

function fillColors(lit: boolean, slate: boolean) {
  if (slate) {
    return {
      core: lit ? "rgba(128, 126, 118, 0.62)" : "rgba(100, 98, 92, 0.5)",
      rim: lit ? "rgba(34, 33, 30, 0.9)" : "rgba(26, 25, 23, 0.86)",
      top: lit ? "rgba(112, 110, 104, 0.55)" : "rgba(92, 90, 84, 0.5)",
      bottom: lit ? "rgba(52, 51, 47, 0.6)" : "rgba(42, 41, 38, 0.58)",
    };
  }

  return {
    core: lit ? "rgba(122, 104, 70, 0.55)" : "rgba(64, 56, 40, 0.38)",
    rim: lit ? "rgba(28, 23, 14, 0.88)" : "rgba(12, 10, 7, 0.72)",
    top: lit ? "rgba(150, 128, 86, 0.45)" : "rgba(58, 52, 38, 0.32)",
    bottom: lit ? "rgba(60, 50, 32, 0.55)" : "rgba(20, 17, 12, 0.42)",
  };
}

export interface IGoldFrameSkinProps {
  width: number;
  height: number;
  scale: number;
  lit: boolean;
  danger: boolean;
  slate: boolean;
}

export function GoldFrameSkin({ width: rawWidth, height: rawHeight, scale, lit, danger, slate }: IGoldFrameSkinProps) {
  const id = useId().replace(/[^a-z0-9]/gi, "");
  const width = Math.round(rawWidth);
  const height = Math.round(rawHeight);
  const radius = Math.round(11 * scale);
  const stroke = strokeWidth(scale, lit, slate);
  const half = stroke % 2 === 1 ? 0.5 : 0;
  const fill = fillColors(lit, slate);
  const body = concavePath(pad, pad, width, height, radius);
  const line = concavePath(pad + half, pad + half, width - half * 2, height - half * 2, radius);

  return (
    <svg
      className="goldFrameSkin"
      viewBox={`0 0 ${width + pad * 2} ${height + pad * 2}`}
      style={{ left: -pad, top: -pad, width: width + pad * 2, height: height + pad * 2 }}
    >
      <defs>
        <linearGradient id={`goldFrameShade${id}`} x1="0" y1="0" x2="0" y2="1">
          <stop offset="0" stopColor={fill.top} />
          <stop offset="1" stopColor={fill.bottom} />
        </linearGradient>
        <radialGradient id={`goldFrameGlow${id}`} cx="0.5" cy="0.5" r="0.75">
          <stop offset={lit ? "0.25" : "0.2"} stopColor={fill.core} />
          <stop offset="1" stopColor={fill.rim} />
        </radialGradient>
      </defs>
      <path d={body} fill={`url(#goldFrameShade${id})`} />
      <path d={body} fill={`url(#goldFrameGlow${id})`} />
      <path d={line} fill="none" stroke={strokeColor(lit, danger)} strokeWidth={stroke} />
    </svg>
  );
}
