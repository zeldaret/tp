import { useState } from "react";
import { EMenuKey } from "@/types/input";
import { EBrowseZone } from "@/types/modBrowser";
import type { TBrowseFocus, TBrowseFocusActions, TBrowseFocusCounts } from "@/types/modBrowser";
import { useUiSound } from "@/hooks";
import { clamp } from "@/utils/math/clamp";

const zoneOrder: readonly EBrowseZone[] = [EBrowseZone.Search, EBrowseZone.Categories, EBrowseZone.Toolbar, EBrowseZone.Grid, EBrowseZone.Pager];

const searchItemCount = 2;
const toolbarItemCount = 3;
const pagerItemCount = 2;

function zoneCount(zone: EBrowseZone, counts: TBrowseFocusCounts): number {
  if (zone === EBrowseZone.Search) return searchItemCount;
  if (zone === EBrowseZone.Categories) return counts.categories;
  if (zone === EBrowseZone.Toolbar) return toolbarItemCount;
  if (zone === EBrowseZone.Grid) return counts.cards;

  return pagerItemCount;
}

export function useBrowseFocus(counts: TBrowseFocusCounts, actions: TBrowseFocusActions): TBrowseFocus {
  const sound = useUiSound();
  const [zone, setZone] = useState(EBrowseZone.Grid);
  const [positions, setPositions] = useState<Partial<Record<EBrowseZone, number>>>({});

  const indexOf = (target: EBrowseZone): number => clamp(positions[target] ?? 0, 0, Math.max(0, zoneCount(target, counts) - 1));
  const index = indexOf(zone);
  const count = zoneCount(zone, counts);

  const focus = (target: EBrowseZone, next: number): void => {
    if (target === zone && next === index) return;

    sound.hover();
    setZone(target);
    setPositions((current) => ({ ...current, [target]: next }));
  };

  const moveZone = (step: number): void => {
    let position = zoneOrder.indexOf(zone) + step;
    while (position >= 0 && position < zoneOrder.length) {
      const target = zoneOrder[position];
      if (target && zoneCount(target, counts) > 0) return focus(target, indexOf(target));
      position += step;
    }
  };

  const moveVertically = (step: number): void => {
    const target = index + step * counts.columns;
    if (zone === EBrowseZone.Grid && target >= 0 && target < count) focus(EBrowseZone.Grid, target);
    else moveZone(step);
  };

  const handleKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Left && index > 0) focus(zone, index - 1);
    else if (key === EMenuKey.Right && index < count - 1) focus(zone, index + 1);
    else if (key === EMenuKey.Up) moveVertically(-1);
    else if (key === EMenuKey.Down) moveVertically(1);
    else if (key === EMenuKey.Confirm && count > 0) actions.press(zone, index);
    else if (key === EMenuKey.Prev) actions.turnPage(-1);
    else if (key === EMenuKey.Next) actions.turnPage(1);
    else if (key === EMenuKey.Back) focus(EBrowseZone.Grid, indexOf(EBrowseZone.Grid));
  };

  return { zone, indexOf, focus, handleKey };
}
