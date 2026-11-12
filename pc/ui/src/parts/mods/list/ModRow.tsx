import type { CrNodeHandle } from "creact";
import { EArrowDirection } from "@/types/buttons";
import type { TMod } from "@/types/mods";
import { useUiScale } from "@/hooks";
import { useScrollIntoView } from "@/hooks/lists/useScrollIntoView";
import { ArrowButton } from "@/components/buttons/ArrowButton/ArrowButton";
import { GoldSlab } from "@/components/buttons/GoldSlab";
import { ModTag } from "./ModTag";
import { RowToggle } from "@/components/buttons/RowToggle";
import "./modRow.css";

export interface IModRowProps {
  mod: TMod;
  order: number;
  width: number;
  height: number;
  font: number;
  selected: boolean;
  picked: boolean;
  dim: boolean;
  canUp: boolean;
  canDown: boolean;
  view: CrNodeHandle | null;
  onHover: () => void;
  onPress: () => void;
  onToggle: () => void;
  onMove: (delta: number) => void;
}

export function ModRow({ mod, order, width, height, font, selected, picked, dim, canUp, canDown, view, onHover, onPress, onToggle, onMove }: IModRowProps) {
  const { px } = useUiScale();
  const scrollRef = useScrollIntoView(selected, view);
  const lit = selected || picked;
  const pad = px(16);
  const orderWidth = px(54);
  const arrow = px(16);
  const small = Math.round(font * 0.64);
  const orderFont = Math.round(font * (lit ? 1.05 : 1.3));
  const toggleHeight = Math.round(Math.min(px(44), height * 0.46));

  const nameClass = lit ? "modRowName modRowNameOn" : mod.enabled ? "modRowName" : "modRowName modRowNameOff";

  return (
    <box className="modRow" style={{ width, height, opacity: dim ? 0.45 : 1 }} ref={scrollRef}>
      <GoldSlab width={width} height={height} selected={lit} pressed={false} delay={0} frameScale={0.8} onHover={onHover} onPress={onPress}>
        <box className="modRowBody" style={{ width, height, paddingLeft: pad, paddingRight: pad }}>
          <box className="modRowOrder" style={{ width: orderWidth, height }}>
            {lit && <ArrowButton direction={EArrowDirection.Up} size={arrow} dim={!canUp} onPress={() => onMove(-1)} />}
            <text className={lit ? "modRowOrderNum modRowOrderNumOn" : "modRowOrderNum"} style={{ fontSize: orderFont }}>
              {String(order)}
            </text>
            {lit && <ArrowButton direction={EArrowDirection.Down} size={arrow} dim={!canDown} onPress={() => onMove(1)} />}
          </box>
          <box className="modRowDivider" style={{ height: Math.round(height * 0.62), marginLeft: px(10), marginRight: px(18) }} />
          <box className="modRowText">
            <text className={nameClass} style={{ fontSize: font }}>
              {mod.name}
            </text>
            <box className="modRowSub" style={{ marginTop: px(5) }}>
              <text className="modRowAuthor" style={{ fontSize: small, marginRight: px(12) }}>
                {`by ${mod.author}`}
              </text>
              <text className="modRowVersion" style={{ fontSize: Math.round(small * 0.92), marginRight: px(12) }}>
                {`v${mod.version}`}
              </text>
              <ModTag kind={mod.kind} font={Math.round(font * 0.5)} />
            </box>
          </box>
          <RowToggle value={mod.enabled} width={px(116)} height={toggleHeight} font={Math.round(font * 0.84)} lit={selected && !picked} onToggle={onToggle} />
        </box>
      </GoldSlab>
    </box>
  );
}
