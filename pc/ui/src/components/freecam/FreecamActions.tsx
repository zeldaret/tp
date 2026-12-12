import type { TBox } from "@/types/layout";
import { FrameButton } from "@/components/buttons/FrameButton";
import "./freecamActions.css";

export interface IFreecamActionsProps {
  box: TBox;
  gap: number;
  font: number;
  onFly: () => void;
  onTurnOff: () => void;
}

export function FreecamActions({ box, gap, font, onFly, onTurnOff }: IFreecamActionsProps) {
  const buttonWidth = Math.floor((box.width - gap) / 2);

  return (
    <box className="freecamActions" style={{ left: box.left, top: box.top, width: box.width, height: box.height, gap }}>
      <FrameButton width={buttonWidth} height={box.height} font={font} label="Fly" selected={false} onPress={onFly} />
      <FrameButton width={box.width - buttonWidth - gap} height={box.height} font={font} label="Turn off" selected={false} danger onPress={onTurnOff} />
    </box>
  );
}
