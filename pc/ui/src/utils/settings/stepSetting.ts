import { ESettingKind } from "@/types/settings";
import type { TSettingItem, TSettingValue } from "@/types/settings";
import { quantize } from "@/utils/math/quantize";
import { optionIndex } from "./optionIndex";

export function stepSetting(item: TSettingItem, value: TSettingValue | undefined, delta: number): TSettingValue | undefined {
  if (item.kind === ESettingKind.Toggle) return value !== true;

  if (item.kind === ESettingKind.Slider) {
    const current = typeof value === "number" ? value : item.min;

    return quantize(current + delta * item.step, item.min, item.max, item.step);
  }

  if (item.kind === ESettingKind.Select) {
    const count = item.options.length;

    return item.options[(optionIndex(item, value) + delta + count) % count]?.value;
  }

  return undefined;
}
