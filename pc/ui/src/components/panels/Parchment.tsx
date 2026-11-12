import type { ReactNode } from "react";
import type { TBox } from "@/types/layout";
import { useUiScale } from "@/hooks";
import "./parchment.css";

const swirlPath = "game/blo/letres/zelda_letter_window_base";
const swirlWidth = 150;
const swirlHeight = 60;
const swirlInset = 16;

export interface IParchmentProps {
  box: TBox;
  title: string;
  font: number;
  children?: ReactNode;
}

// TODO make a modular parchment component
export function Parchment({ box, title, font, children }: IParchmentProps) {
  const { px } = useUiScale();
  const padX = px(64);
  const padY = px(84);
  const titleHeight = Math.round(font * 1.9);
  const radius = Math.max(2, px(6));
  const swirl = { width: px(swirlWidth), height: px(swirlHeight) };
  const inset = px(swirlInset);
  const edge = px(10);

  return (
    <box className="parchment" style={{ left: box.left, top: box.top, width: box.width, height: box.height, borderRadius: radius }}>
      <box
        className="parchmentStain"
        style={{ left: Math.round(box.width * 0.08), top: Math.round(box.height * 0.1), width: Math.round(box.width * 0.6), height: Math.round(box.height * 0.5) }}
      />
      <box
        className="parchmentStain parchmentStainDark"
        style={{ left: Math.round(box.width * 0.42), top: Math.round(box.height * 0.5), width: Math.round(box.width * 0.55), height: Math.round(box.height * 0.45) }}
      />
      <box className="parchmentBurn" style={{ width: box.width, height: box.height, borderRadius: radius }} />
      <box
        className="parchmentRule"
        style={{ left: edge, top: edge, width: box.width - edge * 2 - 2, height: box.height - edge * 2 - 2, borderRadius: Math.max(1, radius - 2) }}
      />
      <image className="parchmentSwirl" src={`${swirlPath}/mo_l1_n.png`} style={{ ...swirl, left: inset, top: inset }} />
      <image className="parchmentSwirl" src={`${swirlPath}/mo_r1_n.png`} style={{ ...swirl, right: inset, top: inset }} />
      <image className="parchmentSwirl" src={`${swirlPath}/mo_l2_n.png`} style={{ ...swirl, left: inset, bottom: inset }} />
      <image className="parchmentSwirl" src={`${swirlPath}/mo_r2_n.png`} style={{ ...swirl, right: inset, bottom: inset }} />
      <box className="parchmentHead" style={{ left: padX, top: padY, width: box.width - padX * 2 }}>
        <text className="parchmentTitle" style={{ fontSize: font }}>
          {title}
        </text>
        <box className="parchmentTitleRule" style={{ width: box.width - padX * 2, marginTop: px(8) }} />
      </box>
      <box className="parchmentBody" style={{ left: padX, top: padY + titleHeight, width: box.width - padX * 2, height: box.height - padY * 2 - titleHeight }}>
        {children}
      </box>
    </box>
  );
}
