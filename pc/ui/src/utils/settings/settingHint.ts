import type { TValueItem } from "@/types/settings";

export function settingHint(item: TValueItem | undefined): string | undefined {
  if (!item) return undefined;

  return item.note ? `${item.description}. ${item.note}` : item.description;
}
