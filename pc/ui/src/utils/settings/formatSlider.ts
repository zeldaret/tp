import type { TSliderItem } from "@/types/settings";

export function formatSlider(item: TSliderItem, value: number): string {
  const decimals = (String(item.step).split(".")[1] ?? "").length;

  return `${value.toFixed(decimals)}${item.unit}`;
}
