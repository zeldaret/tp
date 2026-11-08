import type { TBox } from "@/types/layout";
import type { TPauseEntry } from "@/types/pause";
import { GoldSlab } from "@/components/buttons/GoldSlab";
import { useUiScale } from "@/hooks";
import { frameLabelColor } from "@/utils/buttons/frameLabelColor";
import "./pauseSlab.css";

export interface IPauseSlabProps {
  entry: TPauseEntry;
  box: TBox;
  font: number;
  selected: boolean;
  delay: number;
  frameScale?: number;
  showHint?: boolean;
  onHover: () => void;
  onPress: () => void;
}

export function PauseSlab({ entry, box, font, selected, delay, frameScale, showHint = false, onHover, onPress }: IPauseSlabProps) {
  const { px } = useUiScale();
  const danger = entry.danger === true;

  return (
    <box className="pauseSlab" style={{ left: box.left, top: box.top, width: box.width, height: box.height }}>
      <GoldSlab
        width={box.width}
        height={box.height}
        selected={selected}
        pressed={false}
        danger={danger}
        delay={delay}
        frameScale={frameScale}
        onHover={onHover}
        onPress={onPress}
      >
        <box className="pauseSlabBody">
          <text className="pauseSlabLabel" style={{ fontSize: font, color: frameLabelColor(selected, danger) }}>
            {entry.label}
          </text>
          {showHint && entry.hint && (
            <text className="pauseSlabHint" style={{ fontSize: Math.round(font * 0.62), marginTop: px(6) }}>
              {entry.hint}
            </text>
          )}
        </box>
      </GoldSlab>
    </box>
  );
}
