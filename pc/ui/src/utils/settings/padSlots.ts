import { ESettingKind } from "@/types/settings";
import type { TSelectItem, TSettingsCategory, TSettingValues } from "@/types/settings";
import type { TPads } from "@/types/bridge";

const idPrefix = "pad.slot.";
const emptyId = 0;

export function padSlotOf(id: string): number | null {
  return id.startsWith(idPrefix) ? Number(id.slice(idPrefix.length)) : null;
}

export function padSlotValues(pads: TPads | undefined): TSettingValues {
  return Object.fromEntries((pads?.slots ?? []).map((id, slot) => [`${idPrefix}${slot}`, id]));
}

function deviceName(pads: TPads, index: number): string {
  const name = pads.devices[index]?.name ?? "";
  const earlier = pads.devices.slice(0, index).filter((device) => device.name === name).length;

  return earlier > 0 ? `${name} (${earlier + 1})` : name;
}

export function withPadSlots(category: TSettingsCategory, pads: TPads | undefined): TSettingsCategory {
  const hasControls = category.items.some((item) => item.kind === ESettingKind.Controls);
  if (!hasControls || !pads || pads.slots.length === 0) return category;

  const devices = pads.devices.map((device, index) => ({ value: device.id, label: deviceName(pads, index) }));
  const row: TSelectItem = {
    kind: ESettingKind.Select,
    id: `${idPrefix}0`,
    label: "Main Controller",
    description: "Which connected controller you play with",
    options: pads.slots[0] === emptyId ? [{ value: emptyId, label: "Not connected" }, ...devices] : devices,
  };
  const after = category.items.reduce((last, item, index) => (item.kind === ESettingKind.Controls ? index + 1 : last), 0);

  return {
    ...category,
    items: [
      ...category.items.slice(0, after),
      row,
      ...category.items.slice(after),
    ],
  };
}
