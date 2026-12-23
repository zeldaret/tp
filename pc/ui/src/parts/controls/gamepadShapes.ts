export const gamepadViewBox = { x: 6, y: 6, width: 52, height: 46 };

// GameCube controller outline from Kenney's "Input Prompts" pack (CC0): https://kenney.nl/assets/input-prompts
const body = "M32 13.5 Q38.55 13.55 44.9 15.7 46.5 14.9 48.65 15.7 50.7 16.5 51.3 18.7 55.3 21.1 55.55 26.6 L55.95 38.8 Q56.25 47.05 54.8 49.05 53.35 51 51.55 50.35 49.3 49.3 48.85 45.95 48 38.55 46.8 36.75 46.1 40.75 42.35 42.5 38.55 44.3 35.65 41.45 33.2 38.75 33.95 34.95 34.5 33 35.95 31.9 37.2 31 37.35 29.9 L32 29.45 26.65 29.9 Q26.8 31 28 31.9 29.5 33 30 34.95 30.8 38.75 28.35 41.45 25.45 44.3 21.65 42.5 17.9 40.75 17.2 36.75 16 38.55 15.15 45.95 14.7 49.3 12.45 50.35 10.65 51 9.2 49.05 7.75 47.05 8.05 38.8 L8.45 26.6 Q8.7 21.1 12.7 18.7 13.3 16.5 15.35 15.7 17.5 14.9 19.1 15.7 25.45 13.55 32 13.5 Z";

export type TShape = {
  d: string;
  fill: string;
  stroke: string;
  strokeWidth: number;
};

const grey = "#a5a39a";
const green = "#35b548";
const red = "#ee3a40";
const yellow = "#e8a81c";
const purple = "#8f76f0";
const none = "none";

const line = 0.35;

function shape(d: string, color: string, lit: boolean): TShape {
  return { d, fill: lit ? color : none, stroke: lit ? "#ffffff" : color, strokeWidth: line };
}

function circle(x: number, y: number, r: number): string {
  return `M ${x - r} ${y} A ${r} ${r} 0 1 0 ${x + r} ${y} A ${r} ${r} 0 1 0 ${x - r} ${y} Z`;
}

function pill(x: number, y: number, width: number, height: number): string {
  const r = height / 2;

  return `M ${x + r} ${y} L ${x + width - r} ${y} A ${r} ${r} 0 0 1 ${x + width - r} ${y + height} L ${x + r} ${y + height} A ${r} ${r} 0 0 1 ${x + r} ${y} Z`;
}

function arcButton(x: number, y: number, radius: number, thickness: number, from: number, to: number): string {
  const point = (degrees: number, r: number): string => {
    const angle = (degrees * Math.PI) / 180;

    return `${(x + Math.cos(angle) * r).toFixed(2)} ${(y + Math.sin(angle) * r).toFixed(2)}`;
  };
  const half = thickness / 2;
  const outer = radius + half;
  const inner = radius - half;

  return `M ${point(from, outer)} A ${outer} ${outer} 0 0 1 ${point(to, outer)} A ${half} ${half} 0 0 1 ${point(to, inner)} A ${inner} ${inner} 0 0 0 ${point(from, inner)} A ${half} ${half} 0 0 1 ${point(from, outer)} Z`;
}

function stick(x: number, y: number, gate: number, color: string, actions: readonly number[], action: number): TShape[] {
  const sides = 8;
  const knob = (gate * 27) / 40;
  const corners = Array.from({ length: sides }, (_, i) => {
    const angle = (i / sides) * Math.PI * 2 - Math.PI / 2;

    return `${(x + Math.cos(angle) * gate).toFixed(2)} ${(y + Math.sin(angle) * gate).toFixed(2)}`;
  });
  const [up, down, left, right] = actions;
  const reach = gate - knob;
  const dx = action === left ? -reach : action === right ? reach : 0;
  const dy = action === up ? -reach : action === down ? reach : 0;

  return [shape(`M ${corners.join(" L ")} Z`, color, false), shape(circle(x + dx, y + dy, knob), color, dx !== 0 || dy !== 0)];
}

function dpad(x: number, y: number, actions: readonly number[], action: number): TShape[] {
  const w = 1.25;
  const r = 3.7;
  const [up, down, left, right] = actions;
  const arms: readonly (readonly [number | undefined, number, number, number, number])[] = [
    [up, -w, -r, w * 2, r - w],
    [down, -w, w, w * 2, r - w],
    [left, -r, -w, r - w, w * 2],
    [right, w, -w, r - w, w * 2],
  ];
  const lit = arms
    .filter(([armAction]) => armAction === action)
    .map(([, left, top, width, height]) => shape(`M ${x + left} ${y + top} h ${width} v ${height} h ${-width} Z`, grey, true));
  const outline = `M ${x - w} ${y - r} h ${w * 2} v ${r - w} h ${r - w} v ${w * 2} h ${w - r} v ${r - w} h ${-w * 2} v ${w - r} h ${w - r} v ${-w * 2} h ${r - w} Z`;

  return [...lit, shape(outline, grey, false)];
}

export function gamepadShapes(action: number): TShape[] {
  const is = (value: number): boolean => action === value;

  return [
    { d: body, fill: "#2a2823", stroke: "#8d7a45", strokeWidth: 0.3 },
    shape(pill(13, 8.6, 11, 2.6), grey, is(4)),
    shape(pill(40, 8.6, 11, 2.6), grey, is(5)),
    shape(pill(43, 12, 8, 1.8), purple, is(6)),
    ...stick(18, 25, 4.8, grey, [12, 13, 14, 15], action),
    ...stick(40, 37, 4.2, yellow, [16, 17, 18, 19], action),
    ...dpad(24, 37, [8, 9, 10, 11], action),
    shape(circle(32, 25, 1.5), grey, is(7)),
    shape(circle(46, 24, 3.1), green, is(0)),
    shape(circle(39.8, 28, 1.9), red, is(1)),
    shape(arcButton(46, 24, 6.3, 1.9, -22, 26), grey, is(2)),
    shape(arcButton(46, 24, 6.3, 1.9, 222, 270), grey, is(3)),
  ];
}
