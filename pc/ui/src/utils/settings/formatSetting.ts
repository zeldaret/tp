import { ESettingKind } from "@/types/settings";
import type { TSettingItem, TSettingValue } from "@/types/settings";
import { formatSlider } from "./formatSlider";
import { optionIndex } from "./optionIndex";

export function formatSetting(item: TSettingItem, value: TSettingValue | undefined): string {
  if (item.kind === ESettingKind.Toggle) return value === true ? "On" : "Off";
  if (item.kind === ESettingKind.Slider) return formatSlider(item, typeof value === "number" ? value : item.min);
  if (item.kind === ESettingKind.Select) return item.options[optionIndex(item, value)]?.label ?? "";

  if (item.kind === ESettingKind.Controls) return "Open";

  return "";
}
