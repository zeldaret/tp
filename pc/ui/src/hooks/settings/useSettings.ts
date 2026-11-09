 import { useState } from "react";
import { useBridgeEvent, useBridgeQuery } from "creact";
import { EBridgeEvent, EBridgeQuery, EDispatchType } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import type { TSettings, TSettingValue, TSettingValues } from "@/types/settings";
import { useAppBridge } from "@/bridge/useAppBridge";

export function useSettings(): TSettings {
  const bridge = useAppBridge();
  const schema = useBridgeQuery(bridge, EBridgeQuery.SettingsSchema);
  const stored = useBridgeQuery(bridge, EBridgeQuery.SettingsValues);
  const [changed, setChanged] = useState<TSettingValues>({});

  const remember = (id: string, value: TSettingValue): void => setChanged((current) => ({ ...current, [id]: value }));

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.SettingChanged) remember(event.id, event.value);
  });

  const set = (id: string, value: TSettingValue): void => {
    remember(id, value);
    bridge.dispatch({ type: EDispatchType.SettingSet, id, value });
  };

  return { schema: schema.data, values: { ...stored.data, ...changed }, set };
}
