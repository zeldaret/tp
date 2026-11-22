import type { ReactNode } from "react";
import type { TBox } from "@/types/layout";
import { useUiScale } from "@/hooks";
import { panelBody } from "@/utils/panels/panelBody";
import { panelPadding } from "@/utils/panels/panelPadding";
import { PanelFrame } from "./PanelFrame";
import { TitlePlate } from "./TitlePlate";
import "./panel.css";

export interface IPanelProps {
  box: TBox;
  title?: string;
  children?: ReactNode;
}

export function Panel({ box, title, children }: IPanelProps) {
  const ui = useUiScale();
  const { pad, plateHeight } = panelPadding(ui, Boolean(title));
  const body = panelBody(ui, box, Boolean(title));

  return (
    <box className="panel" style={{ left: box.left, top: box.top, width: box.width, height: box.height }}>
      <PanelFrame width={box.width} height={box.height} />
      <box className="panelBody" style={{ left: body.left, top: body.top, width: body.width, height: body.height }}>
        {children}
      </box>
      {title && (
        <TitlePlate box={{ left: pad, top: -Math.round(plateHeight / 2), width: ui.px(230), height: plateHeight }} title={title} />
      )}
    </box>
  );
}
