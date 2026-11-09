import { ESettingKind } from "@/types/settings";
import type { TSettingItem } from "@/types/settings";

export function nextRow(items: readonly TSettingItem[], from: number, delta: number): number {
  for (let index = from + delta; index >= 0 && index < items.length; index += delta) {
    if (items[index]?.kind !== ESettingKind.Header) return index;
  }

  return -1;
}
