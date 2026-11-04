import { useState } from "react";
import type { ReactNode } from "react";
import type { TBox } from "@/types/layout";
import type { TListScroll } from "@/types/lists";
import { useUiScale } from "@/hooks";
import { clamp } from "@/utils/math/clamp";
import { ScrollBar } from "./ScrollBar";
import "./list.css";

export interface IListProps {
  box: TBox;
  count: number;
  itemHeight: number;
  gap: number;
  focus: number;
  renderItem: (index: number, width: number, height: number) => ReactNode;
}

export function List({ box, count, itemHeight, gap, focus, renderItem }: IListProps) {
  const { px } = useUiScale();
  const [scroll, setScroll] = useState<TListScroll>({ focus: -1, offset: 0 });

  const bleed = px(16);
  const stride = itemHeight + gap;
  const contentHeight = Math.max(0, count * stride - gap);
  const viewHeight = box.height - bleed * 2;
  const maxOffset = Math.max(0, contentHeight - viewHeight);
  const barWidth = maxOffset > 0 ? px(20) : 0;
  const barGap = barWidth > 0 ? px(10) : 0;
  const rowWidth = box.width - bleed * 2 - barWidth - barGap;

  let offset = clamp(scroll.offset, 0, maxOffset);
  if (scroll.focus !== focus && focus >= 0 && focus < count) {
    const margin = Math.round(Math.min(viewHeight * 0.18, itemHeight));
    const top = focus * stride;
    if (top - margin < offset) offset = clamp(top - margin, 0, maxOffset);
    else if (top + itemHeight + margin > offset + viewHeight) offset = clamp(top + itemHeight + margin - viewHeight, 0, maxOffset);
    setScroll({ focus, offset });
  }

  return (
    <box className="list" style={{ left: box.left, top: box.top, width: box.width, height: box.height }}>
      <box className="listContent" style={{ width: box.width, height: contentHeight + bleed * 2, transform: `translateY(${-offset}px)` }}>
        {Array.from({ length: count }, (_, i) => {
          const top = i * stride;
          if (top + itemHeight < offset - bleed || top > offset + viewHeight + bleed) return null;

          return (
            <box key={i} className="listItem" style={{ left: bleed, top: bleed + top, width: rowWidth, height: itemHeight }}>
              {renderItem(i, rowWidth, itemHeight)}
            </box>
          );
        })}
      </box>
      {barWidth > 0 && (
        <box className="listBar" style={{ left: box.width - bleed - barWidth, top: bleed }}>
          <ScrollBar
            width={barWidth}
            height={viewHeight}
            offset={offset}
            maxOffset={maxOffset}
            onScroll={(next) => setScroll((current) => ({ focus: current.focus, offset: next }))}
          />
        </box>
      )}
    </box>
  );
}
