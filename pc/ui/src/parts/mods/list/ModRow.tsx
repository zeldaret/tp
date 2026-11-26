import type { CrNodeHandle } from "creact";
import type { TMod } from "@/types/mods";
import { useUiScale } from "@/hooks";
import { useScrollIntoView } from "@/hooks/lists/useScrollIntoView";
import { FrameButton } from "@/components/buttons/FrameButton";
import { GoldSlab } from "@/components/buttons/GoldSlab";
import { RowToggle } from "@/components/buttons/RowToggle";
import { MoveArrows } from "@/components/lists/MoveArrows";
import { RowGrab } from "@/components/lists/RowGrab";
import { ModTag } from "./ModTag";
import "./modRow.css";

export interface IModRowProps {
  mod: TMod;
  index: number;
  width: number;
  height: number;
  pitch: number;
  font: number;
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
  onOpenMenu: () => void;
  onShift: (delta: number) => void;
  onDragStart: () => void;
  onDragTo: (index: number) => void;
  onDragEnd: () => void;
}

export function ModRow({
  mod,
  index,
  width,
  height,
  pitch,
  font,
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
  onOpenMenu,
  onShift,
  onDragStart,
  onDragTo,
  onDragEnd,
}: IModRowProps) {
  const { px } = useUiScale();
  const scrollRef = useScrollIntoView(selected, view);
  const lit = selected || picked;
  const pad = px(16);
  const orderWidth = px(60);
  const small = Math.round(font * 0.64);
  const toggleWidth = px(116);
  const menuWidth = px(128);
  const gap = px(10);
  const toggleHeight = Math.round(Math.min(px(44), height * 0.46));
  const showMenu = Boolean(mod.hasPanel) && !moving;
  const actionsWidth = toggleWidth + (showMenu ? menuWidth + gap : 0);

  const nameClass = lit ? "modRowName modRowNameOn" : mod.enabled ? "modRowName" : "modRowName modRowNameOff";

  return (
    <box className={moving ? "modRow modRowMoving" : "modRow"} style={{ width, height, opacity: dim ? 0.35 : 1 }} ref={scrollRef}>
      <GoldSlab width={width} height={height} selected={lit} pressed={false} delay={0} frameScale={0.8} onHover={onHover} onPress={onPress}>
        <box className="modRowBody" style={{ width, height, paddingLeft: pad, paddingRight: pad }}>
          <box className="modRowOrder" style={{ width: orderWidth, height }}>
            <text className={lit ? "modRowOrderNum modRowOrderNumOn" : "modRowOrderNum"} style={{ fontSize: Math.round(font * 1.5) }}>
              {String(index + 1)}
            </text>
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
          <box style={{ width: actionsWidth, height: toggleHeight }} />
        </box>
        <RowGrab width={width} height={height} index={index} pitch={pitch} onDragStart={onDragStart} onDragTo={onDragTo} onDragEnd={onDragEnd} />
        {showMenu && (
          <box
            className="modRowMenu"
            style={{ top: Math.round((height - toggleHeight) / 2), right: pad + toggleWidth + gap }}
            onClick={(event) => event.stopPropagation()}
          >
            <FrameButton
              width={menuWidth}
              height={toggleHeight}
              font={Math.round(font * 0.72)}
              label="OPEN MENU"
              selected={selected && !picked}
              onHover={onHover}
              onPress={onOpenMenu}
            />
          </box>
        )}
        <box className="modRowToggle" style={{ top: Math.round((height - toggleHeight) / 2), right: pad }}>
          <RowToggle value={mod.enabled} width={toggleWidth} height={toggleHeight} font={Math.round(font * 0.84)} lit={selected && !picked} onToggle={onToggle} />
        </box>
      </GoldSlab>
      {moving && <MoveArrows left={pad + Math.round(orderWidth / 2)} rowHeight={height} canUp={canUp} canDown={canDown} onShift={onShift} />}
    </box>
  );
}
