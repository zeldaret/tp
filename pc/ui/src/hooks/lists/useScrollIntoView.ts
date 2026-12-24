import { useEffect, useRef } from "react";
import { getMaxScroll, getNodeRect, getScrollY, getViewportHeight, scrollTo } from "@getcreact/creact";
import type { CrElement } from "@getcreact/creact";
import { followOffset } from "@/utils/lists/followOffset";

export function useScrollIntoView(followed: boolean, view: CrElement | null): (handle: CrElement | null) => void {
  const rowRef = useRef<CrElement | null>(null);

  useEffect(() => {
    if (!followed || !view || !rowRef.current) return;

    const rowRect = getNodeRect(rowRef.current);
    const viewRect = getNodeRect(view);
    if (!rowRect || !viewRect) return;

    const scrollTop = getScrollY(view);
    const rowTop = rowRect.y - viewRect.y + scrollTop;
    const target = followOffset(rowTop, rowRect.h, scrollTop, getViewportHeight(view), getMaxScroll(view));
    if (target !== scrollTop) scrollTo(view, target);
  }, [followed, view]);

  return (handle) => {
    rowRef.current = handle;
  };
}
