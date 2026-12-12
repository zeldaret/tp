import type { TRowButton } from "@/types/buttons";
import type { TBox } from "@/types/layout";
import { FrameButton } from "@/components/buttons/FrameButton";
import "./actionColumn.css";

export interface IActionColumnProps {
  box: TBox;
  buttons: readonly TRowButton[];
  height: number;
  gap: number;
  font: number;
  focus: number | null;
  onFocus: (index: number) => void;
  onPress: (index: number) => void;
}

export function ActionColumn({ box, buttons, height, gap, font, focus, onFocus, onPress }: IActionColumnProps) {
  return (
    <box className="actionColumn" style={{ left: box.left, top: box.top, width: box.width, height: box.height, gap }}>
      {buttons.map((button, index) => (
        <FrameButton
          key={button.label}
          width={box.width}
          height={height}
          font={font}
          label={button.label}
          danger={button.danger}
          disabled={button.disabled}
          selected={focus === index}
          onHover={() => {
            if (!button.disabled) onFocus(index);
          }}
          onPress={() => onPress(index)}
        />
      ))}
    </box>
  );
}
