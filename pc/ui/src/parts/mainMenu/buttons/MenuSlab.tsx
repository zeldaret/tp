import type { EMenuZone, TMenuEntry } from "@/types/mainMenu";
import { GoldSlab } from "@/components/buttons/GoldSlab";
import { useUiScale } from "@/hooks";
import { useMenu } from "@/hooks/mainMenu/useMenu";
import "./menuSlab.css";

function labelColor(selected: boolean, danger: boolean): string {
  if (danger) return selected ? "#e79a88" : "#c07a6c";

  return selected ? "#fbf3dc" : "#e6dcc0";
}

export interface IMenuSlabProps {
  entry: TMenuEntry;
  zone: EMenuZone;
  index: number;
  width: number;
  height: number;
  delay: number;
  large?: boolean;
  showHint?: boolean;
}

export function MenuSlab({ entry, zone, index, width, height, delay, large = false, showHint = false }: IMenuSlabProps) {
  const { pressed, isFocused, hover, activate } = useMenu();
  const { px } = useUiScale();
  const selected = isFocused(zone, index);
  const danger = entry.danger === true;
  const labelFont = px(large ? 35 : 27);
  const hintFont = px(large ? 21 : 16);

  return (
    <GoldSlab
      width={width}
      height={height}
      selected={selected}
      pressed={pressed === entry.key}
      danger={danger}
      delay={delay}
      onHover={() => hover({ zone, index })}
      onPress={() => activate(entry)}
    >
      <box className="menuSlabBody">
        <text className="menuSlabLabel" style={{ fontSize: labelFont, color: labelColor(selected, danger) }}>
          {entry.label}
        </text>
        {showHint && (
          <text className="menuSlabSub" style={{ fontSize: hintFont, marginTop: px(6) }}>
            {entry.hint}
          </text>
        )}
      </box>
    </GoldSlab>
  );
}
