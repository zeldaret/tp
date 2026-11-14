import type { CrNodeHandle } from "creact";
import type { TTexturePack } from "@/types/texturePacks";
import { useUiScale } from "@/hooks";
import { useScrollIntoView } from "@/hooks/lists/useScrollIntoView";
import { GoldSlab } from "@/components/buttons/GoldSlab";
import { RowToggle } from "@/components/buttons/RowToggle";
import { MoveArrows } from "@/components/lists/MoveArrows";
import { RowGrab } from "@/components/lists/RowGrab";
import "./packRow.css";

export interface IPackRowProps {
  pack: TTexturePack;
  index: number;
  width: number;
  height: number;
  pitch: number;
  font: number;
  allEnabled: boolean;
  selected: boolean;
  picked: boolean;
  moving: boolean;
  dim: boolean;
  canUp: boolean;
  canDown: boolean;
  view: CrNodeHandle | null;
  onHover: () => void;
  onPress: () => void;
  onToggle: () => void;
  onShift: (delta: number) => void;
  onDragStart: () => void;
  onDragTo: (index: number) => void;
  onDragEnd: () => void;
}

export function PackRow({
  pack,
  index,
  width,
  height,
  pitch,
  font,
  allEnabled,
  selected,
  picked,
  moving,
  dim,
  canUp,
  canDown,
  view,
  onHover,
  onPress,
  onToggle,
  onShift,
  onDragStart,
  onDragTo,
  onDragEnd,
}: IPackRowProps) {
  const { px } = useUiScale();
  const scrollRef = useScrollIntoView(selected, view);
  const lit = selected || picked;
  const pad = px(16);
  const rankWidth = px(60);
  const small = Math.round(font * 0.64);
  const toggleWidth = px(116);
  const toggleHeight = Math.round(Math.min(px(44), height * 0.5));

  const nameClass = lit ? "packRowName packRowNameOn" : pack.enabled && allEnabled ? "packRowName" : "packRowName packRowNameOff";

  return (
    <box className={moving ? "packRow packRowMoving" : "packRow"} style={{ width, height, opacity: dim ? 0.35 : 1 }} ref={scrollRef}>
      <GoldSlab width={width} height={height} selected={lit} pressed={false} delay={0} frameScale={0.8} onHover={onHover} onPress={onPress}>
        <box className="packRowBody" style={{ width, height, paddingLeft: pad, paddingRight: pad }}>
          <box className="packRowRank" style={{ width: rankWidth, height }}>
            <text className={lit ? "packRowRankText packRowRankTextOn" : "packRowRankText"} style={{ fontSize: Math.round(font * 1.5) }}>
              {String(index + 1)}
            </text>
          </box>
          <box className="packRowDivider" style={{ height: Math.round(height * 0.62), marginLeft: px(10), marginRight: px(18) }} />
          <box className="packRowText">
            <text className={nameClass} style={{ fontSize: font }}>
              {pack.name}
            </text>
            <text className="packRowSub" style={{ fontSize: small, marginTop: px(5) }}>
              {`texturepacks/${pack.id}`}
            </text>
          </box>
          <box style={{ width: toggleWidth, height: toggleHeight }} />
        </box>
        <RowGrab width={width} height={height} index={index} pitch={pitch} onDragStart={onDragStart} onDragTo={onDragTo} onDragEnd={onDragEnd} />
        <box className="packRowToggle" style={{ top: Math.round((height - toggleHeight) / 2), right: pad }}>
          <RowToggle value={pack.enabled} width={toggleWidth} height={toggleHeight} font={Math.round(font * 0.84)} lit={selected && !picked} onToggle={onToggle} />
        </box>
      </GoldSlab>
      {moving && <MoveArrows left={pad + Math.round(rankWidth / 2)} rowHeight={height} canUp={canUp} canDown={canDown} onShift={onShift} />}
    </box>
  );
}
