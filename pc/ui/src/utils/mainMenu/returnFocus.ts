import { EMenuZone } from "@/types/mainMenu";
import type { EMenuItem, TMenuEntry, TMenuFocus } from "@/types/mainMenu";
import { morePanelItems } from "@/parts/mainMenu/panels/MorePanel";

export function returnFocus(items: readonly TMenuEntry[], item: EMenuItem | undefined): TMenuFocus {
  const moreIndex = morePanelItems.findIndex((entry) => entry.key === item);
  if (moreIndex >= 0) return { zone: EMenuZone.More, index: moreIndex };

  return { zone: EMenuZone.Main, index: Math.max(0, items.findIndex((entry) => entry.key === item)) };
}
