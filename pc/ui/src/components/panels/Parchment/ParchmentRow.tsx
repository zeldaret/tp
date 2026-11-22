import type { ReactNode } from "react";
import { EParchmentTone } from "@/types/panels";
import { useParchmentScale } from "./parchmentScale";

const toneClasses: Readonly<Record<EParchmentTone, string>> = {
  [EParchmentTone.Plain]: "parchmentRowValue",
  [EParchmentTone.Note]: "parchmentRowValue parchmentRowNote",
  [EParchmentTone.Good]: "parchmentRowValue parchmentRowGood",
  [EParchmentTone.Mono]: "parchmentRowMono",
};

export interface IParchmentRowProps {
  label: string;
  tone?: EParchmentTone;
  children: ReactNode;
}

export function ParchmentRow({ label, tone = EParchmentTone.Plain, children }: IParchmentRowProps) {
  const { bodyFont, smallFont, labelWidth, gap } = useParchmentScale();

  return (
    <box className="parchmentRow" style={{ marginBottom: Math.round(gap / 2) }}>
      <text className="parchmentKey" style={{ fontSize: smallFont, width: labelWidth }}>
        {label}
      </text>
      <text className={toneClasses[tone]} style={{ fontSize: tone === EParchmentTone.Mono ? Math.round(bodyFont * 0.86) : bodyFont }}>
        {children}
      </text>
    </box>
  );
}
