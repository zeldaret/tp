import { frameLabelColor } from "@/utils/buttons/frameLabelColor";
import { GoldSlab } from "./GoldSlab";
import "./frameButton.css";

export interface IFrameButtonProps {
  width: number;
  height: number;
  font: number;
  label: string;
  selected: boolean;
  danger?: boolean;
  disabled?: boolean;
  pressed?: boolean;
  onHover?: () => void;
  onPress: () => void;
}

export function FrameButton({
  width,
  height,
  font,
  label,
  selected,
  danger = false,
  disabled = false,
  pressed = false,
  onHover,
  onPress,
}: IFrameButtonProps) {
  const lit = selected && !disabled;

  return (
    <box className={disabled ? "frameButton frameButtonDisabled" : "frameButton"}>
      <GoldSlab
        width={width}
        height={height}
        selected={lit}
        pressed={pressed && !disabled}
        delay={0}
        danger={danger}
        frameScale={0.7}
        onHover={() => onHover?.()}
        onPress={() => {
          if (!disabled) onPress();
        }}
      >
        <text className="frameButtonLabel" style={{ fontSize: font, color: frameLabelColor(lit, danger) }}>
          {label}
        </text>
      </GoldSlab>
    </box>
  );
}
