import type { ReactNode } from "react";
import "./parchmentRow.css";

export interface IParchmentRowProps {
  label: string;
  labelWidth: number;
  labelFont: number;
  font: number;
  gap: number;
  mono?: boolean;
  children: ReactNode;
}

export function ParchmentRow({ label, labelWidth, labelFont, font, gap, mono = false, children }: IParchmentRowProps) {
  return (
    <box className="parchmentRow" style={{ marginBottom: gap }}>
      <text className="parchmentKey" style={{ fontSize: labelFont, width: labelWidth }}>
        {label}
      </text>
      <text className={mono ? "parchmentRowMono" : "parchmentText"} style={{ fontSize: Math.round(mono ? font * 0.86 : font) }}>
        {children}
      </text>
    </box>
  );
}
