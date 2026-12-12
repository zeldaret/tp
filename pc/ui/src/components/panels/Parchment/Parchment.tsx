import type { ReactNode } from "react";
import { EFormFactor } from "@/types/engine";
import type { TBox } from "@/types/layout";
import type { TParchmentScale } from "@/types/panels";
import { useUiScale } from "@/hooks";
import { ParchmentScale } from "./parchmentScale";
import "./parchment.css";

const swirlPath = "game/blo/letres/zelda_letter_window_base";
const swirlWidth = 150;
const swirlHeight = 60;
const swirlInset = 16;
const phoneSwirlScale = 0.6;

export interface IParchmentProps {
  box: TBox;
  title: string;
  fadeKey?: string;
  children?: ReactNode;
}

export function Parchment({ box, title, fadeKey, children }: IParchmentProps) {
  const { px, formFactor } = useUiScale();
  const phone = formFactor === EFormFactor.Phone;
  const swirlScale = phone ? phoneSwirlScale : 1;
  const padX = px(phone ? 32 : 64);
  const padY = px(phone ? 40 : 84);
  const titleFont = px(phone ? 26 : 28);
  const titleHeight = Math.round(titleFont * (phone ? 1.6 : 1.9));
  const radius = Math.max(2, px(6));
  const swirl = { width: px(swirlWidth * swirlScale), height: px(swirlHeight * swirlScale) };
  const inset = px(swirlInset * swirlScale);
  const edge = px(10);
  const scale: TParchmentScale = {
    width: box.width - padX * 2,
    bodyFont: px(20),
    smallFont: px(16),
    labelWidth: px(124),
    glyph: px(26),
    gap: px(14),
  };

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
      <box className="parchmentHead" style={{ left: padX, top: padY, width: scale.width }}>
        <text className="parchmentTitle" style={{ fontSize: titleFont }}>
          {title}
        </text>
        <box className="parchmentTitleRule" style={{ width: scale.width, marginTop: px(8) }} />
      </box>
      <box className="parchmentBody" style={{ left: padX, top: padY + titleHeight, width: scale.width, height: box.height - padY * 2 - titleHeight }}>
        <ParchmentScale.Provider value={scale}>
          <box key={fadeKey} className={fadeKey ? "parchmentContent parchmentContentFade" : "parchmentContent"}>
            {children}
          </box>
        </ParchmentScale.Provider>
      </box>
    </box>
  );
}
