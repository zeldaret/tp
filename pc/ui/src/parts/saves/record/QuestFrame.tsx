import { useId } from "react";
import type { ReactNode } from "react";
import type { TBox } from "@/types/layout";
import { useUiScale } from "@/hooks";
import { concavePath } from "@/utils/math/concavePath";
import "./questFrame.css";

const stroke = 2;

export interface IQuestFrameProps {
  box: TBox;
  children: ReactNode;
}

export function QuestFrame({ box, children }: IQuestFrameProps) {
  const id = useId().replace(/[^a-z0-9]/gi, "");
  const { px } = useUiScale();
  const width = Math.round(box.width);
  const height = Math.round(box.height);
  const outer = px(12);
  const radius = px(13);
  const innerRadius = px(9);
  const half = stroke / 2;

  return (
    <box className="questFrame" style={{ left: box.left, top: box.top, width, height }}>
      <svg className="questFrameSkin" viewBox={`0 0 ${width} ${height}`} style={{ width, height }}>
        <defs>
          <linearGradient id={`questFrameShade${id}`} x1="0" y1="0" x2="0" y2="1">
            <stop offset="0" stopColor="#5a564c" />
            <stop offset="1" stopColor="#3a3832" />
          </linearGradient>
        </defs>
        <path d={concavePath(half, half, width - stroke, height - stroke, radius)} fill={`url(#questFrameShade${id})`} stroke="#a8a290" strokeWidth={stroke} />
        <path
          d={concavePath(outer + half, outer + half, width - outer * 2 - stroke, height - outer * 2 - stroke, innerRadius)}
          fill="#000000"
          stroke="#c9c2ac"
          strokeWidth={stroke}
        />
      </svg>
      <box className="questFrameInner" style={{ left: outer + stroke, top: outer + stroke, width: width - outer * 2 - stroke * 2, height: height - outer * 2 - stroke * 2 }}>
        {children}
      </box>
    </box>
  );
}
