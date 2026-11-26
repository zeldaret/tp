import type { ReactNode } from "react";
import { EParchmentTone } from "@/types/panels";
import { useParchmentScale } from "./parchmentScale";

export interface IParchmentTextProps {
  tone?: EParchmentTone.Plain | EParchmentTone.Note;
  small?: boolean;
  children: ReactNode;
}

export function ParchmentText({ tone = EParchmentTone.Plain, small = false, children }: IParchmentTextProps) {
  const { width, bodyFont, smallFont, gap } = useParchmentScale();
  const fontSize = small || tone === EParchmentTone.Note ? smallFont : bodyFont;

  return (
    <text
      className={tone === EParchmentTone.Note ? "parchmentNote" : "parchmentText"}
      style={{ fontSize, width, lineHeight: `${Math.round(fontSize * 1.45)}px`, marginBottom: gap }}
    >
      {children}
    </text>
  );
}
