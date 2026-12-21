import { useEffect, useRef, useState } from "react";
import { getNodeRect } from "@getcreact/creact";
import type { CrElement } from "@getcreact/creact";
import type { TSettingPeek, TValueItem } from "@/types/settings";

const peekHoldMS = 1500;

export function useSettingPeek(focusedItem: TValueItem | undefined, held: boolean): TSettingPeek {
  const anchorRef = useRef<CrElement | null>(null);
  const [peekId, setPeekId] = useState<string | null>(null);
  const [dragging, setDragging] = useState(false);
  const [changeCount, setChangeCount] = useState(0);

  const focusedId = focusedItem?.id;
  const item = focusedId !== undefined && focusedId === peekId ? focusedItem : undefined;
  const rect = item ? getNodeRect(anchorRef.current) : null;

  useEffect(() => {
    if (peekId === null || focusedId === peekId) return;

    setPeekId(null);
    setDragging(false);
  }, [focusedId, peekId]);

  useEffect(() => {
    if (peekId === null || dragging || held) return;

    const hide = setTimeout(() => setPeekId(null), peekHoldMS);

    return () => clearTimeout(hide);
  }, [peekId, dragging, held, changeCount]);

  const anchor = (handle: CrElement | null): void => {
    anchorRef.current = handle;
  };

  const show = (shown: TValueItem): void => {
    if (!shown.preview) return;

    setPeekId(shown.id);
    setChangeCount((count) => count + 1);
  };

  const drag = (dragged: TValueItem, active: boolean): void => {
    if (!dragged.preview) return;

    setDragging(active);
    if (active) show(dragged);
  };

  const hide = (): void => setPeekId(null);

  return { item, rect, dragging, anchor, show, drag, hide };
}
