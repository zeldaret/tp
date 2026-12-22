import { useBridgeQuery } from "creact";
import { EBridgeQuery } from "@/types/bridge";
import type { TSettings } from "@/types/settings";
import { useAppBridge } from "@/bridge/useAppBridge";
import { useSettingValues } from "./useSettingValues";
import { groupControls } from "@/utils/settings/groupControls";

export function useSettings(): TSettings {
  const bridge = useAppBridge();
  const schema = useBridgeQuery(bridge, EBridgeQuery.SettingsSchema);
  const { values, set } = useSettingValues();

  return { schema: schema.data?.map(groupControls) ?? null, values, set };
}
