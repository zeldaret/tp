import { EFormFactor } from "@/types/engine";
import { EMenuZone } from "@/types/mainMenu";
import { GoldSlab } from "@/components/buttons/GoldSlab";
import { useUiScale } from "@/hooks";
import { useMenu } from "@/hooks/mainMenu/useMenu";
import { SaveSlot } from "./SaveSlot";
import "./continueCard.css";

export interface IContinueCardProps {
  delay: number;
  width: number;
  height: number;
}

export function ContinueCard({ delay, width, height }: IContinueCardProps) {
  const { items, pressed, isFocused, hover, activate } = useMenu();
  const { px, formFactor } = useUiScale();
  const entry = items[0];
  if (!entry) return null;

  const selected = isFocused(EMenuZone.Main, 0);
  const labelColor = selected ? "#fbf3dc" : "#e6dcc0";

  return (
    <GoldSlab
      width={width}
      height={height}
      selected={selected}
      pressed={pressed === entry.key}
      delay={delay}
      onHover={() => hover({ zone: EMenuZone.Main, index: 0 })}
      onPress={() => activate(entry)}
    >
      {formFactor === EFormFactor.Phone ? (
        <box className="continueCardBody continueCardBodyStacked" style={{ width, height, padding: px(32), gap: px(20) }}>
          <text className="continueCardLabel" style={{ fontSize: px(40), color: labelColor }}>
            {entry.label}
          </text>
          <box className="continueCardSlotStacked">
            <SaveSlot />
          </box>
        </box>
      ) : (
        <box className="continueCardBody" style={{ width, height, paddingLeft: px(36), paddingRight: px(30) }}>
          <box className="continueCardHead" style={{ left: px(34), height }}>
            <text className="continueCardLabel" style={{ fontSize: px(35), color: labelColor }}>
              {entry.label}
            </text>
          </box>
          <box className="continueCardSlot" style={{ paddingRight: px(56) }}>
            <SaveSlot />
          </box>
        </box>
      )}
    </GoldSlab>
  );
}
