import { EMenuZone } from "@/types/mainMenu";
import type { TMenuEntry, TMenuFocus } from "@/types/mainMenu";
import { BOTTOM_ITEMS } from "@/parts/mainMenu/buttons/MenuSecondary";
import { morePanelItems } from "@/parts/mainMenu/panels/MorePanel";

export function focusedEntry(focus: TMenuFocus, items: readonly TMenuEntry[]): TMenuEntry | undefined {
  if (focus.zone === EMenuZone.More) return morePanelItems[focus.index];
  if (focus.zone === EMenuZone.Bottom) return BOTTOM_ITEMS[focus.index];

  return items[focus.index];
}
