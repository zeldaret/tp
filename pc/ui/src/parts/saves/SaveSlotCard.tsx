import type { TSaveSlot } from "@/types/saves";
import { useUiScale } from "@/hooks";
import { GoldSlab } from "@/components/buttons/GoldSlab";
import { SaveSummary } from "@/components/saves/SaveSummary";
import "./saveSlotCard.css";

export interface ISaveSlotCardProps {
  width: number;
  height: number;
  slot: TSaveSlot;
  selected: boolean;
  delay?: number;
  onHover?: () => void;
  onPress?: () => void;
}

export function SaveSlotCard({ width, height, slot, selected, delay = 0, onHover, onPress }: ISaveSlotCardProps) {
  const { px } = useUiScale();
  const numberWidth = Math.round(Math.min(px(110), height * 0.9));
  const bodyWidth = width - numberWidth - px(30);
  const summarySize = Math.min((height * 0.84) / 135, (bodyWidth - px(30)) / 657);

  return (
    <GoldSlab
      width={width}
      height={height}
      selected={selected}
      pressed={false}
      delay={delay}
      slate
      onHover={() => onHover?.()}
      onPress={() => onPress?.()}
    >
      <box className="saveSlotCard" style={{ width, height }}>
        <box className="saveSlotCardNumber" style={{ width: numberWidth, height }}>
          <text
            className={selected ? "saveSlotCardNumeral saveSlotCardNumeralOn" : "saveSlotCardNumeral"}
            style={{ fontSize: Math.round(Math.min(px(46), height * 0.42)) }}
          >
            {slot.index + 1}
          </text>
        </box>
        <box className="saveSlotCardRule" style={{ height: Math.round(height * 0.56) }} />
        <box className="saveSlotCardMain" style={{ width: bodyWidth, height }}>
          {slot.empty ? (
            <text
              className={selected ? "saveSlotCardEmpty saveSlotCardEmptyOn" : "saveSlotCardEmpty"}
              style={{ fontSize: Math.round(Math.min(px(27), height * 0.26)) }}
            >
              Empty Quest Log
            </text>
          ) : (
            <SaveSummary save={slot} size={summarySize} />
          )}
        </box>
      </box>
    </GoldSlab>
  );
}
