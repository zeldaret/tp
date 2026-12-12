import type { TSetupButton } from "@/types/setup";
import { FrameButton } from "@/components/buttons/FrameButton";
import "./setupActionStack.css";

export interface ISetupActionStackProps {
  buttons: readonly TSetupButton[];
  width: number;
  height: number;
  gap: number;
  font: number;
  focus: number;
  onFocus: (index: number) => void;
  onPress: (index: number) => void;
}

export function SetupActionStack({ buttons, width, height, gap, font, focus, onFocus, onPress }: ISetupActionStackProps) {
  return (
    <box className="setupActionStack" style={{ width }}>
      {buttons.map((button, index) => (
        <box key={button.label} className="setupActionStackItem" style={{ marginTop: index === 0 ? 0 : gap }}>
          <FrameButton
            width={width}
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
        </box>
      ))}
    </box>
  );
}
