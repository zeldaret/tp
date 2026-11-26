import { useEffect, useState } from "react";
import type { TWordmarkStroke } from "@/types/wordmark";
import {
  WORDMARK_DURATION_MS,
  WORDMARK_FILL,
  WORDMARK_STROKES,
  WORDMARK_STROKE_WIDTH,
  WORDMARK_VIEW_BOX,
} from "./wordmarkGeometry";

function dashOffsetAt({ frames }: TWordmarkStroke, percent: number): number {
  const first = frames[0];
  const last = frames[frames.length - 1];
  if (!first || !last) return 0;
  if (percent <= first[0]) return first[1];

  for (let i = 1; i < frames.length; i++) {
    const [p1, v1] = frames[i]!;
    if (percent <= p1) {
      const [p0, v0] = frames[i - 1]!;

      return v0 + ((v1 - v0) * (percent - p0)) / (p1 - p0);
    }
  }

  return last[1];
}

export interface IWordmarkProps {
  className: string;
  animate?: boolean;
  onWritten?: () => void;
}

export function Wordmark({ className, animate = true, onWritten }: IWordmarkProps) {
  const [percent, setPercent] = useState(animate ? 0 : 100);

  useEffect(() => {
    if (!animate) return;

    let raf = 0;
    let start = -1;

    const step = (now: number): void => {
      if (start < 0) start = now;

      const next = Math.min(100, ((now - start) / WORDMARK_DURATION_MS) * 100);
      setPercent(next);
      if (next < 100) raf = requestAnimationFrame(step);
      else onWritten?.();
    };

    raf = requestAnimationFrame(step);

    return () => cancelAnimationFrame(raf);
  }, [animate, onWritten]);

  if (!animate) {
    return (
      <svg className={className} viewBox={WORDMARK_VIEW_BOX}>
        <path d={WORDMARK_FILL} fill="currentColor" />
      </svg>
    );
  }

  return (
    <svg className={className} viewBox={WORDMARK_VIEW_BOX}>
      <defs>
        {WORDMARK_STROKES.map((stroke, i) => (
          <clipPath key={i} id={`wordmarkClip${i}`} clipPathUnits="userSpaceOnUse">
            <path d={stroke.outline} />
          </clipPath>
        ))}
        <mask id="wordmarkMask" maskUnits="userSpaceOnUse">
          {WORDMARK_STROKES.map((stroke, i) => (
            <g key={i} clipPath={`url(#wordmarkClip${i})`}>
              <path
                d={stroke.skeleton}
                fill="none"
                stroke="#fff"
                strokeWidth={WORDMARK_STROKE_WIDTH}
                strokeLinecap="butt"
                strokeLinejoin="round"
                strokeDasharray={stroke.dash}
                style={{ strokeDashoffset: dashOffsetAt(stroke, percent) }}
              />
            </g>
          ))}
        </mask>
      </defs>
      <g mask="url(#wordmarkMask)">
        <path d={WORDMARK_FILL} fill="currentColor" />
      </g>
    </svg>
  );
}
