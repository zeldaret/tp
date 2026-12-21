import { useState } from "react";
import type { ReactNode } from "react";
import type { CrElement } from "@getcreact/creact";
import type { TBox } from "@/types/layout";
import { useUiScale } from "@/hooks";
import { ScrollBar } from "./ScrollBar";
import "./list.css";

export interface IListProps {
  box: TBox;
  gap: number;
  children: (rowWidth: number, view: CrElement | null) => ReactNode;
}

export function List({ box, gap, children }: IListProps) {
  const { px } = useUiScale();
  const [view, setView] = useState<CrElement | null>(null);
  const bleed = px(16);
  const barWidth = px(20);
  const barGap = px(10);
  const contentWidth = box.width - barWidth - barGap;
  const rowWidth = contentWidth - bleed * 2;

  return (
    <box className="list" style={{ left: box.left, top: box.top, width: box.width, height: box.height }}>
      <box className="listView" style={{ width: contentWidth, height: box.height }} ref={setView}>
        <box className="listContent" style={{ width: contentWidth, padding: bleed, gap }}>
          {children(rowWidth, view)}
        </box>
      </box>
      <box className="listBar" style={{ left: box.width - bleed - barWidth, top: bleed }}>
        <ScrollBar view={view} width={barWidth} height={box.height - bleed * 2} />
      </box>
    </box>
  );
}
