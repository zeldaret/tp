import { ESettingKind } from "@/types/settings";
import type { TControlsItem, TRebindItem, TSchemaCategory, TSettingItem, TSettingsCategory } from "@/types/settings";

const titles = { keyboard: "Keyboard Controls", gamepad: "Controller Controls" } as const;

export function groupControls(category: TSchemaCategory): TSettingsCategory {
  const items: TSettingItem[] = [];
  const groups = new Map<TRebindItem["source"], TRebindItem[]>();

  for (const item of category.items) {
    if (item.kind !== ESettingKind.Rebind) {
      items.push(item);
      continue;
    }

    const group = groups.get(item.source);
    if (group) {
      group.push(item);
      continue;
    }

    const created = [item];
    groups.set(item.source, created);
    const row: TControlsItem = {
      kind: ESettingKind.Controls,
      id: `controls.${item.source}`,
      label: titles[item.source],
      description: "See and change every binding",
      source: item.source,
      items: created,
    };
    items.push(row);
  }

  const controls = items.filter((item) => item.kind === ESettingKind.Controls);
  const others = items.filter((item) => item.kind !== ESettingKind.Controls);
  const kept = others.filter((item, index) => {
    const next = others[index + 1];

    return item.kind !== ESettingKind.Header || (next !== undefined && next.kind !== ESettingKind.Header);
  });

  return { ...category, items: [...controls, ...kept] };
}
