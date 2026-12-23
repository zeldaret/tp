import { useBridgeQuery } from "@getcreact/creact";
import { EBridgeQuery } from "@/types/bridge";
import type { TSettings, TSettingValue } from "@/types/settings";
import { useAppBridge } from "@/bridge/useAppBridge";
import { useSettingValues } from "./useSettingValues";
import { groupControls } from "@/utils/settings/groupControls";
import { padSlotOf, padSlotValues, withPadSlots } from "@/utils/settings/padSlots";
import { usePads } from "@/hooks/input/usePads";

export function useSettings(): TSettings {
  const bridge = useAppBridge();
  const schema = useBridgeQuery(bridge, EBridgeQuery.SettingsSchema);
  const { values, set } = useSettingValues();

  const { pads, assign } = usePads();

  const change = (id: string, value: TSettingValue): void => {
    const slot = padSlotOf(id);
    if (slot === null) set(id, value);
    else assign(slot, Number(value));
  };

  return {
    schema: schema.data?.map((category) => withPadSlots(groupControls(category), pads)) ?? null,
    values: { ...values, ...padSlotValues(pads) },
    set: change,
  };
}
