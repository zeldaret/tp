import { useBridgeQuery } from "@getcreact/creact";
import { EBridgeQuery } from "@/types/bridge";
import type { TSettings } from "@/types/settings";
import { useAppBridge } from "@/bridge/useAppBridge";
import { useSettingValues } from "./useSettingValues";

export function useSettings(): TSettings {
  const bridge = useAppBridge();
  const schema = useBridgeQuery(bridge, EBridgeQuery.SettingsSchema);
  const { values, set } = useSettingValues();

  return { schema: schema.data, values, set };
}
