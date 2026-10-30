import { useEffect, useState } from "react";
import { MARK_CELLS, MARK_COLUMNS, MARK_GAP, MARK_ROWS, TWILIGHT_MOTES } from "./rainfallMark";
import { TwilightMote } from "./TwilightMote";
import "./squaresL.css";

function dampedSpring(t: number): number {
  const clamped = Math.max(0, Math.min(1, t));
  const decay = Math.exp(-0.45 * clamped * 8);
  const wobble = Math.cos(clamped * Math.PI * 2.4 - Math.PI * 0.15);
  return 1 - decay * wobble;
}

export interface ISquaresLProps {
  unit: number;
  tilt: number;
  fallInDelayMs: number;
  fallInDurationMs: number;
}

export function SquaresL({ unit, tilt, fallInDelayMs, fallInDurationMs }: ISquaresLProps) {
  const [angle, setAngle] = useState(0);

  useEffect(() => {
    let raf = 0;
    let start = 0;
    const step = (now: number): void => {
      if (start === 0) start = now;
      const t = (now - start) / fallInDurationMs;
      setAngle(tilt * dampedSpring(t));
      if (t < 1) raf = requestAnimationFrame(step);
    };
    const delay = setTimeout(() => {
      raf = requestAnimationFrame(step);
    }, fallInDelayMs);
    return () => {
      clearTimeout(delay);
      cancelAnimationFrame(raf);
    };
  }, [tilt, fallInDelayMs, fallInDurationMs]);

  const gap = unit * MARK_GAP;
  const side = unit - gap;
  const width = unit * MARK_COLUMNS - gap;
  const height = unit * MARK_ROWS - gap;
  const radians = (angle * Math.PI) / 180;
  const cos = Math.cos(radians);
  const sin = Math.sin(radians);

  return (
    <box className="squaresL" style={{ width, height }}>
      {MARK_CELLS.map((cell, i) => {
        const cx = cell.x * unit + side / 2;
        const cy = cell.y * unit + side / 2;
        const px = cx - width / 2;
        const py = cy - height / 2;
        const rx = cos * px - sin * py + width / 2;
        const ry = sin * px + cos * py + height / 2;
        return (
          <box
            key={i}
            className="squaresLCell"
            style={{
              left: cell.x * unit,
              top: cell.y * unit,
              width: side,
              height: side,
              backgroundColor: cell.color,
              transform: `matrix(${cos},${sin},${-sin},${cos},${rx - cx},${ry - cy})`,
            }}
          />
        );
      })}
      {TWILIGHT_MOTES.map((mote, i) => (
        <TwilightMote key={i} mote={mote} unit={unit} startMs={fallInDelayMs + fallInDurationMs} />
      ))}
    </box>
  );
}
