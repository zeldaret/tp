import { EArrowDirection } from "@/types/buttons";
import type { ESavesTool, TSavesRail } from "@/types/saves";
import { ArrowButton } from "@/components/buttons/ArrowButton/ArrowButton";
import { GoldSlab } from "@/components/buttons/GoldSlab";
import { ActionColumn } from "./ActionColumn";
import { fileTools } from "./fileTools";
import "./fileRail.css";

export interface IFileRailProps {
  rail: TSavesRail;
  font: number;
  buttonHeight: number;
  buttonFont: number;
  gap: number;
  label: string;
  detail: string;
  index: number;
  total: number;
  focused: boolean;
  tool: ESavesTool | null;
  onPrev: () => void;
  onNext: () => void;
  onOpen: () => void;
  onHover: () => void;
  onFocusTool: (tool: ESavesTool) => void;
  onTool: (tool: ESavesTool) => void;
}

export function FileRail({
  rail,
  font,
  buttonHeight,
  buttonFont,
  gap,
  label,
  detail,
  index,
  total,
  focused,
  tool,
  onPrev,
  onNext,
  onOpen,
  onHover,
  onFocusTool,
  onTool,
}: IFileRailProps) {
  const { card, switcher, tools, arrowSize } = rail;
  const switchable = total > 1;
  const arrowZone = { width: switcher.height, height: switcher.height };

  return (
    <>
      <box className="fileRailCard" style={{ left: card.left, top: card.top }}>
        <GoldSlab width={card.width} height={card.height} selected={focused} pressed={false} delay={0} frameScale={0.7} onHover={onHover} onPress={onOpen}>
          <box className="fileRailText" style={{ width: card.width, height: card.height }}>
            <text className={focused ? "fileRailName fileRailNameOn" : "fileRailName"} style={{ fontSize: font }}>
              {label}
            </text>
            <text className="fileRailDetail" style={{ fontSize: rail.detailFont, marginTop: Math.round(rail.detailFont * 0.5) }}>
              {detail}
            </text>
          </box>
        </GoldSlab>
      </box>
      <box className="fileRailSwitcher" style={{ left: switcher.left, top: switcher.top, width: switcher.width, height: switcher.height }}>
        <box className="fileRailArrow" style={arrowZone} onClick={onPrev}>
          <ArrowButton direction={EArrowDirection.Left} size={arrowSize} dim={!switchable} onPress={onPrev} />
        </box>
        <text className="fileRailCount" style={{ fontSize: rail.countFont }}>
          {`File ${index + 1} of ${total}`}
        </text>
        <box className="fileRailArrow" style={arrowZone} onClick={onNext}>
          <ArrowButton direction={EArrowDirection.Right} size={arrowSize} dim={!switchable} onPress={onNext} />
        </box>
      </box>
      <ActionColumn
        box={tools}
        buttons={fileTools}
        height={buttonHeight}
        gap={gap}
        font={buttonFont}
        focus={tool}
        onFocus={onFocusTool}
        onPress={onTool}
      />
    </>
  );
}
