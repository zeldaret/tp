import { useState } from "react";
import type { TPendingSetting, TSettingConfirm, TSettings, TSettingValue, TValueItem } from "@/types/settings";

export function useSettingConfirm(settings: TSettings): TSettingConfirm {
  const [pending, setPending] = useState<TPendingSetting | null>(null);

  const track = (item: TValueItem, previous: TSettingValue | undefined): void => {
    if (!item.confirm || previous === undefined) return;

    setPending((current) => (current?.item.id === item.id ? current : { item, previous }));
  };

  const keep = (): void => setPending(null);

  const revert = (): void => {
    if (pending) settings.set(pending.item.id, pending.previous);
    setPending(null);
  };

  return { pending, track, keep, revert };
}
