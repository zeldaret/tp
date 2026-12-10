import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";

export function viewerLegend(inMenu: boolean): readonly TLegendEntry[] {
  return [
    { key: EMenuKey.Confirm, label: inMenu ? "Hide from Menu" : "Show in Menu" },
    { key: EMenuKey.Extra, label: "Delete" },
    { key: EMenuKey.Back, label: "Close" },
  ];
}
