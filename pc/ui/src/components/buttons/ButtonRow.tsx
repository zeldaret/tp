import type { TRowButton } from "@/types/buttons";
import type { TBox } from "@/types/layout";
import { FrameButton } from "./FrameButton";
import "./buttonRow.css";

export interface IButtonRowProps {
  buttons: readonly TRowButton[];
  buttonWidth: number;
  height: number;
  gap: number;
  font: number;
  focus: number | null;
  box?: TBox;
  onFocus: (index: number) => void;
  onPress: (index: number) => void;
}

export function ButtonRow({ buttons, buttonWidth, height, gap, font, focus, box, onFocus, onPress }: IButtonRowProps) {
  const placement = box ? { left: box.left, top: box.top, width: box.width, height: box.height } : { height };

  return (
    <box className={box ? "buttonRow buttonRowPlaced" : "buttonRow"} style={placement}>
      {buttons.map((button, i) => (
        <box key={button.label} className="buttonRowItem" style={{ marginLeft: i === 0 ? 0 : gap }}>
          <FrameButton
            width={buttonWidth}
            height={height}
            font={font}
            label={button.label}
            danger={button.danger}
            disabled={button.disabled}
            selected={focus === i}
            onHover={() => {
              if (!button.disabled) onFocus(i);
            }}
            onPress={() => onPress(i)}
          />
        </box>
      ))}
    </box>
  );
}
