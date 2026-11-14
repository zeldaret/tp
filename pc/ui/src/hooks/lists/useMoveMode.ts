import { useEffect, useState } from "react";
import type { TMoveMode } from "@/types/lists";
import { moveItem } from "@/utils/lists/moveItem";

type TDraft<TItem> = {
  items: TItem[];
  pickedId: string | null;
  startIndex: number;
  dragging: boolean;
};

const noItems: never[] = [];

export function useMoveMode<TItem extends { id: string }>(source: TItem[] | null): TMoveMode<TItem> {
  const [draft, setDraft] = useState<TDraft<TItem> | null>(null);
  const loaded = source ?? noItems;

  useEffect(() => {
    setDraft((current) => (current?.pickedId ? current : null));
  }, [loaded]);

  const items = draft?.items ?? loaded;
  const index = draft?.pickedId ? items.findIndex((item) => item.id === draft.pickedId) : -1;
  const picked = items[index] ?? null;

  const start = (position: number): void => {
    const item = items[position];
    if (item) setDraft({ items, pickedId: item.id, startIndex: position, dragging: false });
  };

  const startDrag = (position: number): void => {
    const item = items[position];
    if (item) setDraft({ items, pickedId: item.id, startIndex: position, dragging: true });
  };

  const shift = (delta: number): void => {
    if (!draft || index < 0) return;

    setDraft({ ...draft, items: moveItem(items, index, index + delta) });
  };

  const moveTo = (position: number): void => {
    setDraft((current) => {
      if (!current?.pickedId) return current;

      const from = current.items.findIndex((item) => item.id === current.pickedId);
      const to = Math.max(0, Math.min(position, current.items.length - 1));
      if (from === to) return current;

      return { ...current, items: moveItem(current.items, from, to) };
    });
  };

  const place = (): void => {
    if (draft) setDraft({ ...draft, pickedId: null, dragging: false });
  };

  const cancel = (): void => setDraft(null);

  return {
    items,
    picked,
    index,
    startIndex: draft?.startIndex ?? -1,
    dragging: picked !== null && (draft?.dragging ?? false),
    start,
    startDrag,
    shift,
    moveTo,
    place,
    cancel,
  };
}
