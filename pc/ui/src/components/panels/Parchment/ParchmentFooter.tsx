import type { ReactNode } from "react";
import { useParchmentScale } from "./parchmentScale";

export interface IParchmentFooterProps {
  children: ReactNode;
}

export function ParchmentFooter({ children }: IParchmentFooterProps) {
  const { gap } = useParchmentScale();

  return (
    <box className="parchmentFooter" style={{ gap: Math.round(gap * 0.7) }}>
      {children}
    </box>
  );
}
