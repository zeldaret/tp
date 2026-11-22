import { EArrowDirection } from "@/types/buttons";
import { EMenuKey } from "@/types/input";
import type { TBox } from "@/types/layout";
import { useUiScale } from "@/hooks";
import { ArrowButton } from "@/components/buttons/ArrowButton/ArrowButton";
import { GoldSlab } from "@/components/buttons/GoldSlab";
import { PromptGlyph } from "@/components/buttons/PromptGlyph";
import "./fileBar.css";

export interface IFileBarProps {
  box: TBox;
  font: number;
  label: string;
  detail: string;
  index: number;
  total: number;
  focused: boolean;
  onPrev: () => void;
  onNext: () => void;
  onOpen: () => void;
  onHover: () => void;
}

export function FileBar({ box, font, label, detail, index, total, focused, onPrev, onNext, onOpen, onHover }: IFileBarProps) {
  const { px } = useUiScale();
  const glyph = Math.round(Math.min(box.height * 0.6, px(32)));
  const arrow = Math.round(Math.min(box.height * 0.62, px(34)));
  const spacing = px(12);
  const arrowGap = px(22);
  const side = glyph + spacing + arrow + arrowGap;
  const mainWidth = box.width - side * 2;
  const switchable = total > 1;
  const countFont = Math.round(font * 0.62);

  return (
    <box className="fileBar" style={{ left: box.left, top: box.top, width: box.width, height: box.height }}>
      <box className="fileBarGlyph" style={{ marginRight: spacing, opacity: switchable ? 1 : 0.35 }}>
        <PromptGlyph action={EMenuKey.Prev} size={glyph} />
      </box>
      <ArrowButton direction={EArrowDirection.Left} size={arrow} dim={!switchable} onPress={onPrev} />
      <box className="fileBarMain" style={{ marginLeft: arrowGap, marginRight: arrowGap }}>
        <GoldSlab width={mainWidth} height={box.height} selected={focused} pressed={false} delay={0} frameScale={0.7} onHover={onHover} onPress={onOpen}>
          <box className="fileBarText">
            <text className={focused ? "fileBarName fileBarNameOn" : "fileBarName"} style={{ fontSize: font }}>
              {label}
            </text>
            <text className="fileBarDetail" style={{ fontSize: countFont, marginLeft: px(16) }}>
              {detail}
            </text>
          </box>
          <box className="fileBarCount" style={{ right: px(20), top: Math.round((box.height - countFont * 1.2) / 2) }}>
            <text className="fileBarCountText" style={{ fontSize: countFont }}>
              {`${index + 1} / ${total}`}
            </text>
          </box>
        </GoldSlab>
      </box>
      <ArrowButton direction={EArrowDirection.Right} size={arrow} dim={!switchable} onPress={onNext} />
      <box className="fileBarGlyph" style={{ marginLeft: spacing, opacity: switchable ? 1 : 0.35 }}>
        <PromptGlyph action={EMenuKey.Next} size={glyph} />
      </box>
    </box>
  );
}
