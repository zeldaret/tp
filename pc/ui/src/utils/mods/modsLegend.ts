import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import { EModsZone } from "@/types/mods";
import type { TModsFocus } from "@/types/mods";
import { confirmBackLegend } from "@/components/buttons/prompts";

const listLegend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Toggle" },
  { key: EMenuKey.Extra, label: "Move" },
  { key: EMenuKey.Back, label: "Back" },
];

const pickedLegend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Place" },
  { key: EMenuKey.Back, label: "Cancel" },
];

export function modsLegend(focus: TModsFocus): readonly TLegendEntry[] {
  if (focus.picked) return pickedLegend;
  if (focus.zone === EModsZone.List && focus.mod) return listLegend;

  return confirmBackLegend;
}
