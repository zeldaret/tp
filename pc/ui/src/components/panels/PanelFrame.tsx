import { useUiScale } from "@/hooks";
import { strokeWidth } from "@/engine/boxes";
import "./panel.css";

export interface IPanelFrameProps {
  width: number;
  height: number;
}

export function PanelFrame({ width, height }: IPanelFrameProps) {
  const { scale, px } = useUiScale();
  const border = strokeWidth(scale);
  const inset = px(7);

  return (
    <box className="panelFrame" style={{ width, height, borderRadius: px(14), borderWidth: border }}>
      <box
        className="panelInner"
        style={{ left: inset, top: inset, width: width - inset * 2 - border * 2, height: height - inset * 2 - border * 2, borderRadius: px(9) }}
      />
    </box>
  );
}
