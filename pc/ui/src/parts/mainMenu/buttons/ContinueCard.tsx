import { EMenuZone } from "@/types/mainMenu";
import { GoldSlab } from "@/components/buttons/GoldSlab";
import { useUiScale } from "@/hooks";
import { useMenu } from "@/hooks/mainMenu/useMenu";
import { SaveSlot } from "./SaveSlot";
import "./continueCard.css";

export interface IContinueCardProps {
  delay: number;
}

export function ContinueCard({ delay }: IContinueCardProps) {
  const { items, pressed, isFocused, hover, activate } = useMenu();
  const { px } = useUiScale();
  const entry = items[0];
  if (!entry) return null;

  const width = px(1040);
  const height = px(176);
  const selected = isFocused(EMenuZone.Main, 0);

  return (
    <GoldSlab
      width={width}
      height={height}
      selected={selected}
      pressed={pressed === entry.key}
      delay={delay}
      slate
      onHover={() => hover({ zone: EMenuZone.Main, index: 0 })}
      onPress={() => activate(entry)}
    >
      <box
        className="continueCardBody"
        style={{ width, height, paddingLeft: px(36), paddingRight: px(30) }}
      >
        <box className="continueCardHead" style={{ left: px(34), height }}>
          <text className="continueCardLabel" style={{ fontSize: px(35), color: selected ? "#fbf3dc" : "#e6dcc0" }}>
            {entry.label}
          </text>
        </box>
        <box className="continueCardSlot" style={{ paddingRight: px(56) }}>
          <SaveSlot />
        </box>
      </box>
    </GoldSlab>
  );
}
