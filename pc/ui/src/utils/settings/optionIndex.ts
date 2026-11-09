import type { TSelectItem, TSettingValue } from "@/types/settings";

export function optionIndex(item: TSelectItem, value: TSettingValue | undefined): number {
  const target = Number(value);
  let best = 0;
  item.options.forEach((option, index) => {
    const bestOption = item.options[best];
    if (bestOption && Math.abs(option.value - target) < Math.abs(bestOption.value - target)) best = index;
  });

  return best;
}
