import type { CrNodeHandle } from "creact";
import type { TTexturePack } from "@/types/texturePacks";
import { useUiScale } from "@/hooks";
import { useScrollIntoView } from "@/hooks/lists/useScrollIntoView";
import { GoldSlab } from "@/components/buttons/GoldSlab";
import { RowToggle } from "@/components/buttons/RowToggle";
import "./packRow.css";

export interface IPackRowProps {
  pack: TTexturePack;
  rank: number;
  width: number;
  height: number;
  font: number;
  allEnabled: boolean;
  selected: boolean;
  picked: boolean;
  view: CrNodeHandle | null;
  onHover: () => void;
  onPress: () => void;
  onToggle: () => void;
}

export function PackRow({ pack, rank, width, height, font, allEnabled, selected, picked, view, onHover, onPress, onToggle }: IPackRowProps) {
  const { px } = useUiScale();
  const scrollRef = useScrollIntoView(selected, view);
  const lit = selected || picked;
  const pad = px(16);
  const small = Math.round(font * 0.64);
  const toggleHeight = Math.round(Math.min(px(44), height * 0.5));

  return (
    <box className="packRow" ref={scrollRef}>
      <GoldSlab width={width} height={height} selected={lit} pressed={false} delay={0} frameScale={0.8} onHover={onHover} onPress={onPress}>
        <box className="packRowBody" style={{ width, height, paddingLeft: pad, paddingRight: pad }}>
          <box className="packRowRank" style={{ width: px(54), height }}>
            <text className={lit ? "packRowRankText packRowRankTextOn" : "packRowRankText"} style={{ fontSize: Math.round(font * 1.3) }}>
              {String(rank)}
            </text>
          </box>
          <box className="packRowDivider" style={{ height: Math.round(height * 0.62), marginLeft: px(10), marginRight: px(18) }} />
          <box className="packRowText">
            <text className={lit ? "packRowName packRowNameOn" : pack.enabled && allEnabled ? "packRowName" : "packRowName packRowNameOff"} style={{ fontSize: font }}>
              {pack.name}
            </text>
            <text className="packRowSub" style={{ fontSize: small, marginTop: px(5) }}>
              {`texturepacks/${pack.id}`}
            </text>
          </box>
          <RowToggle value={pack.enabled} width={px(116)} height={toggleHeight} font={Math.round(font * 0.84)} lit={selected && !picked} onToggle={onToggle} />
        </box>
      </GoldSlab>
    </box>
  );
}
