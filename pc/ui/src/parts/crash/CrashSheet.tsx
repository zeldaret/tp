import type { ReactNode } from "react";
import type { TBox } from "@/types/layout";
import { useUiScale } from "@/hooks";
import { Panel } from "@/components/panels/Panel";
import "./crashSheet.css";

export interface ICrashSheetProps {
  box: TBox;
  title: string;
  onClose: () => void;
  children: ReactNode;
}

export function CrashSheet({ box, title, onClose, children }: ICrashSheetProps) {
  const { screen } = useUiScale();

  return (
    <box className="crashSheet" style={{ width: screen.width, height: screen.height }} onClick={onClose}>
      <box className="crashSheetPanel" onClick={(event) => event.stopPropagation()}>
        <Panel box={box} title={title}>
          {children}
        </Panel>
      </box>
    </box>
  );
}
